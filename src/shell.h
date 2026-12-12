#ifndef SHELL_H
#define SHELL_H

#define SHELL_LINE_MAX 32   /* max command length incl. terminator */

void shell_init(void);   /* print banner and first prompt */
void shell_poll(void);   /* call from main loop; never blocks */

#endif
