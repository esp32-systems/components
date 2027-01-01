// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      arguments.c
//      Purpose :   The PC's command line, which starts a file in the same way in every system.
//      Date :      1st January 2027
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//          <program> game.zip          Start a file that is anywhere on the PC
//          <program> -start /game.zip  Start one that is on the storage
//
//      What that means is different in each system : a cartridge, a tape and keys to type, a disk in
//      drive 8. So both become that system's own options here, and its main.c never sees them. They are
//      -load <file>, unless start.h in the application's directory says otherwise. It can have :
//
//          #define START_RULES  ".d64 .d81 : -8 %s -type run\"*\"\\n" , "* : -load %p"
//              For those extensions, or any, these options. %p is the file's path on the PC, and %s its
//              path on the storage, which is %d and then %n. A file that is outside the storage seems to be in /started there,
//              with what is in the same directory. An option first, as in "-c64 .d64 : ", is a rule only for
//              when that was given too.
//          #define START_OWN
//              The system has a -start of its own.
//
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include "runtime.h"
#include "common_module.h"
#include "apphelp.h"
#ifdef START_FILE
#include START_FILE
#endif
#ifndef START_RULES
#define START_RULES "* : -load %p"
#endif

#define MOST_ADDED  (16)
#define MOST_TEXT   (4096)

const char *startedDirectory = NULL;                                                // What /started is, or NULL

static const char *const rules[] = { START_RULES };
static int argumentCount = 0;
static char **arguments = NULL;

static const char *_LastSlash(const char *name) {
    const char *slash = strrchr(name,'/');
    #ifdef _WIN32
    const char *other = strrchr(name,'\\');
    if (other != NULL && (slash == NULL || other > slash)) slash = other;
    if (slash == NULL && isalpha((unsigned char)name[0]) && name[1] == ':') slash = name + 1;
    #endif
    return slash;
}

static bool _IsFile(const char *name) {
    struct stat info;
    return stat(name,&info) == 0 && !S_ISDIR(info.st_mode);
}

/**
 * @brief      Is an option one that has no value after it ? --help's text says : -turbo, but -speed <n>.
 */
static bool _IsFlag(const char *option) {
    static const char *const runtimes[] = { "-headless","-debug","-uart",NULL };
    for (int i = 0;runtimes[i] != NULL;i++) if (strcmp(option,runtimes[i]) == 0) return true;
    const int size = strlen(option);
    for (const char *line = APP_HELP;line != NULL && *line != '\0';line = (strchr(line,'\n') == NULL) ? NULL : strchr(line,'\n') + 1) {
        const char *p = line + strspn(line," ");
        bool found = false;
        while (*p == '-') {                                                         // Each of  -pal -ntsc  or  -disk0, -disk1 <f>
            const int length = strcspn(p," ,\n");
            if (length == size && strncmp(p,option,size) == 0) found = true;
            p += length;
            if (*p == ',') p++;
            if (*p == ' ') p++;
        }
        if (found) return *p != '<' && *p != '[';
    }
    return false;
}

/**
 * @brief      Which argument is the file to start, if any is ? It is the first, or is after the value of an
 *             option or one that has none, and is there.
 */
static int _FindFile(int count,char **list) {
    bool isValue = false;                                                           // This one is the last one's
    for (int i = 0;i < count;i++) {
        if (isValue) { isValue = false;continue; }
        if (list[i][0] == '-' && list[i][1] != '\0') {
            if (strcmp(list[i],"-control") == 0) isValue = i + 1 < count && atoi(list[i+1]) != 0;
            else isValue = !_IsFlag(list[i]);
        } else if (i == 0 || _IsFile(list[i])) return i;
    }
    return -1;
}

static bool _IsGiven(const char *option,int size) {
    for (int i = 0;i < argumentCount;i++) if ((int)strlen(arguments[i]) == size && strncmp(arguments[i],option,size) == 0) return true;
    return false;
}

/**
 * @brief      Is a rule, which is up to end, for this file ? An option in it has to have been given too.
 */
static bool _IsFor(const char *extensions,const char *end,const char *name) {
    while (extensions < end) {
        extensions += strspn(extensions," ");
        const int size = strcspn(extensions," :");
        if (size == 0) return false;
        if (extensions[0] == '-') {
            if (!_IsGiven(extensions,size)) return false;
            extensions += size;
            continue;
        }
        if (size == 1 && extensions[0] == '*') return true;
        const int length = strlen(name);
        if (length > size && strncasecmp(name + length - size,extensions,size) == 0) return true;
        extensions += size;
    }
    return false;
}

/**
 * @brief      The options that start a file, from the first of the rules that is for it.
 *
 * @param[in]  onPC       Its path on the PC
 * @param[in]  onStorage  And on the storage
 * @param      list       Where to put them
 *
 * @return     How many. 0 : it isn't a file that the system has a rule for
 */
static int _AddOptions(const char *onPC,const char *onStorage,char **list) {
    static char text[MOST_TEXT],directory[1024];
    int count = 0,used = 0;
    snprintf(directory,sizeof(directory),"%.*s",(strrchr(onStorage,'/') == onStorage) ? 1 : (int)(strrchr(onStorage,'/') - onStorage),onStorage);
    for (int r = 0;r < (int)(sizeof(rules)/sizeof(rules[0]));r++) {
        const char *p = strchr(rules[r],':');
        if (p == NULL || !_IsFor(rules[r],p,onPC)) continue;
        for (p = p + 1 + strspn(p + 1," ");*p != '\0' && count < MOST_ADDED;p += strspn(p," ")) {
            list[count++] = text + used;
            for (;*p != '\0' && *p != ' ';p++) {
                char one[2] = { *p,'\0' };
                const char *add = one;
                if (p[0] == '%' && p[1] == 'p') { add = onPC;p++; }
                else if (p[0] == '%' && p[1] == 's') { add = onStorage;p++; }
                else if (p[0] == '%' && p[1] == 'd') { add = directory;p++; }
                else if (p[0] == '%' && p[1] == 'n') { add = strrchr(onStorage,'/') + 1;p++; }
                if (used + strlen(add) + 2 > sizeof(text)) return 0;
                strcpy(text + used,add);used += strlen(add);
            }
            text[used++] = '\0';
        }
        return count;
    }
    return 0;
}

/**
 * @brief      Keep the command line, for the application, with the file to start made into its options.
 *
 * @return     false if that file isn't there, or isn't one it can start. It has said so.
 */
bool SYSSetArguments(int argc,char *argv[]) {
    static char directory[1024],onPC[2048],onStorage[1024];
    argumentCount = argc - 1;arguments = argv + 1;
    int at = _FindFile(argumentCount,arguments),size = 1;
    if (at >= 0) {
        const char *name = arguments[at],*slash = _LastSlash(name);
        if (!_IsFile(name)) { printf("%s : there is no such file. --help has the options.\n",name);return false; }
        snprintf(directory,sizeof(directory),"%.*s",(slash == NULL) ? 1 : (int)(slash + 1 - name),(slash == NULL) ? "." : name);
        startedDirectory = directory;
        snprintf(onPC,sizeof(onPC),"%s",name);
        snprintf(onStorage,sizeof(onStorage),"/started/%s",(slash == NULL) ? name : slash + 1);
    }
    #ifndef START_OWN
    const char *storage = ".";
    for (int i = 0;i < argumentCount - 1;i++) if (strcmp(arguments[i],"-storage") == 0) storage = arguments[i+1];
    for (int i = 0;i < argumentCount - 1 && at < 0;i++) if (strcmp(arguments[i],"-start") == 0) {
        const char *name = arguments[i+1];
        at = i;size = 2;
        snprintf(onStorage,sizeof(onStorage),"%s%s",(name[0] == '/') ? "" : "/",name);
        if (snprintf(onPC,sizeof(onPC),"%s%s",storage,onStorage) >= (int)sizeof(onPC) || !_IsFile(onPC)) { printf("%s : there is no such file on the storage.\n",name);return false; }
    }
    #endif
    if (at < 0) return true;
    char **list = malloc((argc + MOST_ADDED) * sizeof(char *));
    if (list == NULL) return false;
    memcpy(list,arguments,at * sizeof(char *));
    const int added = _AddOptions(onPC,onStorage,list + at);
    if (added == 0) { printf("%s : this isn't a kind of file that %s starts.\n",onPC,APP_NAME);free(list);return false; }
    memcpy(list + at + added,arguments + at + size,(argumentCount - at - size) * sizeof(char *));
    argumentCount += added - size;arguments = list;
    return true;
}

/**
 * @return     The number of command line arguments (after the program's name).
 */
int COMArgumentCount(void) {
    return argumentCount;
}

/**
 * @return     Argument n (0 is the first after the program's name), or NULL.
 */
char *COMArgument(int n) {
    return (n >= 0 && n < argumentCount) ? arguments[n] : NULL;
}
