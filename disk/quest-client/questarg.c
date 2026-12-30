/* QUEST address [port]: start of the DOS client with the server given on the command line.
 * quest_core.c is built with -Dmain=quest_main -fi=questarg.h, otherwise unchanged. */
#include <stdio.h>
#include <string.h>
char quest_server[32], quest_port[6] = "6540";
extern int quest_main(void);
int main(int argc, char **argv)
{
    if (argc < 2 || strlen(argv[1]) > 31 || (argc > 2 && strlen(argv[2]) > 5)) {
        printf("Quest of the Four - usage: QUEST address [port]\n"
               "address = the computer that runs quest_server.py (31 letters at most)\n"
               "https://github.com/joergr72idb/quest-of-the-four\n");
        return 1;
    }
    strcpy(quest_server, argv[1]);
    if (argc > 2) strcpy(quest_port, argv[2]);
    return quest_main();
}
