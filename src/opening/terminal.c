// terminal.c -- a text terminal on the screen, with commands and a history. The game was built with it, but nobody uses it: no other
// file calls these functions
//
// The names and the shape look like the terminal of the sample framework that came with RenderWare 3 (guess: that source wasn't at
// hand), like skeleton.c and sky.c in kernelRW/. The `return;` at the end of void functions is the original's: the debug info shows it
// for RsTerminalHistoryScrollUp, RsTerminalHistoryScrollDown and RsTerminalDestroy. The others have the same two free lines in front of
// the closing brace, as in skeleton.c, where the Japanese release has the jumps. That release doesn't have this file.

#include "common.h"

RsTerminal *gCurrentTerminal = NULL;    // while a command runs, the terminal it was typed in

/*
================
terminal_help

The command help: lists all commands, in columns that are a multiple of 4 wide
================
*/
static void terminal_help(RwChar *args)
{
    int i;
    int tabwidth;
    int col;

    if (!gCurrentTerminal) {
        return;
    }

    tabwidth = 0;
    i = 0;
    while (gCurrentTerminal->commands[i].fp) {
        if (tabwidth < rwstrlen(gCurrentTerminal->commands[i].command)) {
            tabwidth = rwstrlen(gCurrentTerminal->commands[i].command);
        }
        i++;
    }
    tabwidth += 4;
    tabwidth &= ~3;

    i = 0;
    col = 0;
    while (gCurrentTerminal->commands[i].fp) {
        RsTerminalPrintf(gCurrentTerminal, "%-*s", tabwidth, gCurrentTerminal->commands[i].command);

        col += tabwidth;
        if (col + tabwidth >= gCurrentTerminal->width - 2) {
            RsTerminalPrintf(gCurrentTerminal, "\n");
            col = 0;
        }
        i++;
    }
    RsTerminalPrintf(gCurrentTerminal, "\n");
}

/*
================
terminal_quit

The command quit
================
*/
static void terminal_quit(RwChar *args)
{
    RsEventHandler(rsQUITAPP, NULL);

    return;
}

/*
================
GetDefaultCommands

The commands that every terminal has. numDefaultCommands may be NULL; the entry without a function at the end doesn't count
================
*/
static RsTerminalCommandDictionaryEntry *GetDefaultCommands(RwInt32 *numDefaultCommands)
{
    static RsTerminalCommandDictionaryEntry defaultCommands[3] = {
        { "help", terminal_help },
        { "quit", terminal_quit },
        { "", NULL }
    };

    if (numDefaultCommands) {
        *numDefaultCommands = 2;
    }

    return defaultCommands;
}

/*
================
RsTerminalTabCompletion

Completes the last word in front of the cursor to the first command that begins with it. Returns FALSE if there is none
================
*/
RwBool RsTerminalTabCompletion(RsTerminal *term)
{
    if (term) {
        if (term->cursorX > 0 && term->commands) {
            RwChar *line;
            RwChar *word;
            RwChar *match;
            RwInt32 i;

            term->screen[term->cursorY * term->width + term->cursorX] = '\0';

            line = &term->screen[term->cursorY * term->width];

            word = rwstrrchr(line, ' ');

            if (!word) {
                if (rwstrlen(line) == term->cursorX) {
                    word = line;
                }
            } else {
                word++;
            }

            if (word) {
                i = 0;
                while (term->commands[i].fp) {
                    match = rwstrstr(term->commands[i].command, word);
                    if (match == term->commands[i].command) {
                        rwstrcpy(word, term->commands[i].command);
                        term->cursorX = rwstrlen(line);
                        return TRUE;
                    }
                    i++;
                }
            }
        }
    }
    return FALSE;
}

/*
================
RsTerminalGetState
================
*/
RsTerminalState RsTerminalGetState(RsTerminal *term)
{
    return term->state;
}

/*
================
RsTerminalSetState
================
*/
void RsTerminalSetState(RsTerminal *term, RsTerminalState state)
{
    term->state = state;

    return;
}

/*
================
RsTerminalSetFontColor
================
*/
void RsTerminalSetFontColor(RsTerminal *term, RwRGBA *fore, RwRGBA *back)
{
    RtCharsetSetColors(term->font, fore, back);

    return;
}

/*
================
RsTerminalPrintChar

Puts a character at the cursor, or does what a control character says. A line that is full goes on in the next one
================
*/
void RsTerminalPrintChar(RsTerminal *term, RwUInt8 c)
{
    switch (c) {
    case '\n':
    case '\r':
        term->screen[term->cursorY * term->width + term->cursorX] = '\0';

        term->cursorX = 0;
        term->cursorY++;

        while (term->cursorY >= term->height) {
            RsTerminalScroll(term, term->height);
            term->cursorY--;
        }
        break;
    case '\t':
        if (!RsTerminalTabCompletion(term)) {
            term->cursorX = (term->cursorX + 8) & ~7;

            if (term->cursorX >= term->width) {
                term->cursorX = 0;
            }
        }
        break;
    case '\b':
        if (term->cursorX) {
            term->cursorX--;
        }

        term->screen[term->cursorY * term->width + term->cursorX] = ' ';
        break;
    case 127:    // delete
        break;
    default:
        term->screen[term->cursorY * term->width + term->cursorX] = c;

        term->cursorX++;

        if (term->cursorX >= term->width) {
            term->cursorY++;
            term->cursorX = 0;
        }

        while (term->cursorY >= term->height) {
            RsTerminalScroll(term, term->height);

            term->cursorY--;
        }
        break;
    }

    return;
}

/*
================
RsTerminalScroll

Moves the text up by a line, below the locked lines and in the first `lines` lines
================
*/
void RsTerminalScroll(RsTerminal *term, RwInt32 lines)
{
    RwInt32 i;
    RwChar *src;
    RwChar *dst;

    src = &term->screen[term->width * (term->lockedLines + 1)];
    dst = &term->screen[term->width * term->lockedLines];

    for (i = 0; i < lines - term->lockedLines - 1; i++) {
        memcpy(dst, src, term->width);

        src += term->width;
        dst += term->width;
    }

    memset(dst, 0, term->width);

    return;
}

/*
================
RsTerminalHistoryScrollUp

Puts the line before in the history where the cursor is
================
*/
void RsTerminalHistoryScrollUp(RsTerminal *term)
{
    if (term->history) {
        RwChar *line;
        RwInt32 i;

        i = term->historyRead - 1;
        if (i < 0) {
            i = term->historyLength - 1;
        }
        line = &term->history[i * term->width];
        if (rwstrlen(line) || i == term->historyWrite) {
            rwstrncpy(&term->screen[term->cursorY * term->width], line, term->width - 1);

            term->cursorX = rwstrlen(line);
            term->historyRead = i;
        }
    }

    return;
}

/*
================
RsTerminalHistoryScrollDown

The same with the next line
================
*/
void RsTerminalHistoryScrollDown(RsTerminal *term)
{
    if (term->history) {
        RwChar *line;
        RwInt32 i;

        i = term->historyRead + 1;
        if (i >= term->historyLength) {
            i = 0;
        }
        line = &term->history[i * term->width];
        if (rwstrlen(line) || i == term->historyWrite) {
            rwstrncpy(&term->screen[term->cursorY * term->width], line, term->width - 1);

            term->cursorX = rwstrlen(line);
            term->historyRead = i;
        }
    }

    return;
}

/*
================
RsTerminalClear

Empties the screen. The cursor goes to the last line
================
*/
void RsTerminalClear(RsTerminal *term)
{
    memset(term->screen, 0, term->width * term->height);

    term->cursorX = 0;
    term->cursorY = term->height - 1;

    return;
}

/*
================
RsTerminalClearLine
================
*/
void RsTerminalClearLine(RsTerminal *term, RwInt32 line)
{
    if (line < term->height && line >= 0) {
        memset(&term->screen[term->width * line], 0, term->width);
    }

    return;
}

/*
================
RsTerminalClearRestOfLine

Empties a line from the cursor's column on
================
*/
void RsTerminalClearRestOfLine(RsTerminal *term, RwInt32 line)
{
    if (line < term->height && line >= 0) {
        if (term->width != term->cursorX) {
            memset(&term->screen[term->width * line] + term->cursorX, 0, term->width - term->cursorX);
        }
    }

    return;
}

/*
================
RsTerminalLockLines

Keeps the first lines from scrolling. At least two others must be left. Returns FALSE if they aren't
================
*/
RwBool RsTerminalLockLines(RsTerminal *term, RwInt32 lines)
{
    if (lines > term->height - 2 || lines < 0) {
        return FALSE;
    }

    term->lockedLines = lines;
    if (term->cursorY < lines) {
        term->cursorY = lines;
    }
    return TRUE;
}

/*
================
RsTerminalGetLockedLines
================
*/
RwInt32 RsTerminalGetLockedLines(RsTerminal *term)
{
    return term->lockedLines;
}

/*
================
RsTerminalPrint
================
*/
void RsTerminalPrint(RsTerminal *term, RwChar *text)
{
    while (*text) {
        RsTerminalPrintChar(term, *text);

        text++;
    }

    return;
}

/*
================
RsTerminalPrintOnLine

Prints into a line of its own and leaves the cursor where it is
================
*/
RwBool RsTerminalPrintOnLine(RsTerminal *term, RwChar *text, RwInt32 line)
{
    RwInt32 nX;
    RwInt32 nY;

    if (line > term->height || line < 0) {    // BUG: the last line is height - 1
        return FALSE;
    }

    RsTerminalClearLine(term, line);

    nX = term->cursorX;
    nY = term->cursorY;

    term->cursorX = 0;
    term->cursorY = line;

    while (*text) {
        RsTerminalPrintChar(term, *text);

        text++;
    }

    term->cursorX = nX;
    term->cursorY = nY;

    return TRUE;
}

/*
================
RsTerminalPrintProtect

Prints above the line that is being typed
================
*/
void RsTerminalPrintProtect(RsTerminal *term, RwChar *text)
{
    RwInt32 x;

    RsTerminalScroll(term, term->height - 1);
    x = term->cursorX;

    term->cursorX = 0;
    term->cursorY = term->height - 2;
    term->height--;

    while (*text) {
        RsTerminalPrintChar(term, *text);

        text++;
    }

    term->height++;
    term->cursorX = x;
    term->cursorY = term->height - 1;

    return;
}

/*
================
RsTerminalPrintf

Takes 12 arguments behind the format, whether they are there or not, and prints 127 characters at most. Nothing checks that
================
*/
void RsTerminalPrintf(RsTerminal *term, RwChar *sFormat, ...)
{
    RwChar sBuffer[128];
    va_list ap;
    long args[12];
    RwInt32 i;

    va_start(ap, sFormat);
    for (i = 0; i < 12; i++) {
        args[i] = va_arg(ap, long);
    }
    rwsprintf(sBuffer, sFormat, args[0], args[1], args[2], args[3], args[4], args[5], args[6],
            args[7], args[8], args[9], args[10], args[11]);

    RsTerminalPrint(term, sBuffer);

    return;
}

/*
================
RsTerminalUpdate

Call it in every frame, with the key that was pressed or 0. Runs a command when its line is finished, and draws the terminal if there is
a raster. Returns the line that was finished, or NULL. term may be NULL
================
*/
RwChar *RsTerminalUpdate(RsTerminal *term, RwUInt8 key, RwRaster *raster)
{
    RwChar *line = NULL;

    if (term) {
        RwInt32 lockedLines = RsTerminalGetLockedLines(term);
        RwUInt32 state = RsTerminalGetState(term);

        // keep the cursor below the locked lines
        if (lockedLines > term->cursorY) {
            term->cursorY = lockedLines;
        }

        if (state == RSTERMINALSTATEACTIVE) {
            if (key == rsUP) {
                RsTerminalHistoryScrollUp(term);
            }
            if (key == rsDOWN) {
                RsTerminalHistoryScrollDown(term);
            }

            if (key < 128) {
                RsTerminalPrintChar(term, key);
            }

            if (key == '\r') {
                line = &term->screen[(term->cursorY - 1) * term->width];

                // keep the line in the history, and leave an empty one behind it
                if (!term->history) {
                    RsTerminalHistoryCreate(term, 8);
                }
                if (term->history && *line) {
                    rwstrncpy(&term->history[term->historyWrite * term->width], line, term->width - 1);

                    term->historyWrite++;
                    if (term->historyWrite >= term->historyLength) {
                        term->historyWrite = 0;
                    }

                    term->history[term->historyWrite * term->width] = '\0';

                    term->historyRead = term->historyWrite;
                }

                RsTerminalDispatchCommand(term, line);
            }
        }

        if (raster) {
            RwInt32 newPos;
            RwInt32 width;
            RwInt32 height;

            RsTerminalGetPixelSize(term, &width, &height);

            // slide it out of the screen or in: half the way in each frame, and the last dot by itself
            if (state == RSTERMINALSTATEOFF) {
                if (term->position > -height) {
                    newPos = (term->position - height) >> 1;

                    if (newPos == term->position) {
                        term->position--;
                    } else {
                        term->position = newPos;
                    }
                }
            } else {
                if (term->position < 0) {
                    newPos = term->position >> 1;

                    if (newPos == term->position) {
                        term->position++;
                    } else {
                        term->position = newPos;
                    }
                }
            }

            if (term->position > -height) {
                RsTerminalDisplay(term);
            }
        }
    }

    return line;
}

/*
================
RsTerminalDispatchCommand

Runs the command that buffer begins with. Its function gets the rest of the line. Returns FALSE if there is no such command. buffer is cut
at the first blank
================
*/
RwBool RsTerminalDispatchCommand(RsTerminal *term, RwChar *buffer)
{
    RwChar *command;
    RwInt32 i;

    gCurrentTerminal = term;

    command = rwstrtok(buffer, " ");
    if (command) {
        i = 0;
        while (term->commands[i].fp) {
            if (!rwstrcmp(command, term->commands[i].command)) {
                term->commands[i].fp(rwstrtok(NULL, ""));
                gCurrentTerminal = NULL;
                return TRUE;
            }
            i++;
        }
        RsTerminalPrintf(term, "Unknown: <%s>\n", command);
    }

    gCurrentTerminal = NULL;
    return FALSE;
}

/*
================
RsTerminalRender

Draws the terminal in the middle of the screen. This is the default for term->display
================
*/
RwBool RsTerminalRender(RsTerminal *term, void *data)
{
    if (term) {
        RwInt32 width;
        RwInt32 height;
        RwInt32 x;

        RsTerminalGetPixelSize(term, &width, &height);
        x = (RwRasterGetWidth(RwCameraGetRaster(RwCameraGetCurrentCamera())) - width) >> 1;

        RsTerminalRenderPosition(term, x, term->position);
        return TRUE;
    }

    return FALSE;
}

/*
================
RsTerminalGetPixelSize

A character is 8 x 14 dots
================
*/
void RsTerminalGetPixelSize(RsTerminal *term, RwInt32 *width, RwInt32 *height)
{
    if (term && term->font) {
        *width = term->width * 8;
        *height = term->height * 14;
    }

    return;
}

/*
================
RsTerminalDisplay
================
*/
RwBool RsTerminalDisplay(RsTerminal *term)
{
    return term->display(term, term->displayData);
}

/*
================
RsTerminalRenderPosition

Draws the text and the cursor, which blinks
================
*/
void RsTerminalRenderPosition(RsTerminal *term, RwInt32 x, RwInt32 y)
{
    RwChar *cursor = term->screen;
    RwInt32 i;
    RwChar tmpChar[2] = { 0 };
    RwChar *tmpString = RwMalloc(term->width + 1);

    if (tmpString) {
        for (i = 0; i < term->height * 14; i += 14) {
            if (tmpString) {
                memcpy(tmpString, cursor, term->width);
                tmpChar[term->width] = '\0';    // BUG: it means tmpString. This writes behind tmpChar

                RtCharsetPrint(term->font, tmpString, x, i + y);

                cursor += term->width;
            }
        }
        RwFree(tmpString);
    }

    term->blinkCount++;

    if (term->blinkCount > term->blinkWait >> 1) {
        tmpChar[0] = '_';

        RtCharsetPrint(term->font, tmpChar, term->cursorX * 8 + x, term->cursorY * 14 + y);
    }

    if (term->blinkCount > term->blinkWait) {
        term->blinkCount = 0;
    }

    return;
}

/*
================
RsTerminalRemoveCommand

Removes a command. The last one takes its place
================
*/
RwBool RsTerminalRemoveCommand(RsTerminal *term, RwChar *command)
{
    if (term && command) {
        RwInt32 i;

        for (i = 0; i < term->numCommands; i++) {
            RsTerminalCommandDictionaryEntry *target = &term->commands[i];

            if (!rwstrcmp(command, target->command)) {
                RsTerminalCommandDictionaryEntry *source = &term->commands[term->numCommands - 1];

                *target = *source;
                *source = term->commands[term->numCommands--];
                break;
            }
        }
        if (i < term->numCommands) {    // BUG: numCommands is one less now, so for the last command it returns FALSE
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
RsTerminalAddCommand

Adds a command, with a copy of its name. Returns FALSE if something is missing or there is no memory
================
*/
RwBool RsTerminalAddCommand(RsTerminal *term, RsTerminalCommandDictionaryEntry *command)
{
    if (term && command && command->command && command->fp) {
        RsTerminalCommandDictionaryEntry *enlarged;
        RwInt32 bytes;

        bytes = (term->numCommands + 2) * sizeof(RsTerminalCommandDictionaryEntry);

        enlarged = RwRealloc(term->commands, bytes);

        if (enlarged) {
            RsTerminalCommandDictionaryEntry *source = &enlarged[term->numCommands++];
            RsTerminalCommandDictionaryEntry *target = &enlarged[term->numCommands];

            *target = *source;
            *source = *command;

            source->command = RwMalloc(rwstrlen(command->command) + 1);

            rwstrcpy(source->command, command->command);

            term->commands = enlarged;

            return TRUE;
        }
    }
    return FALSE;
}

/*
================
RsTerminalHistoryDestroy
================
*/
void RsTerminalHistoryDestroy(RsTerminal *term)
{
    if (term->history) {
        RwFree(term->history);
        term->history = NULL;

        term->historyLength = 0;
        term->historyWrite = 0;
        term->historyRead = 0;
    }

    return;
}

/*
================
RsTerminalHistoryCreate

Makes a history of nLength lines
================
*/
RwBool RsTerminalHistoryCreate(RsTerminal *term, RwInt32 nLength)
{
    term->history = RwMalloc(term->width * nLength);
    if (term->history) {
        memset(term->history, 0, term->width * nLength);
        term->historyLength = nLength;
        term->historyWrite = 0;
        term->historyRead = 0;
        return TRUE;
    } else {
        return FALSE;
    }
}

/*
================
RsTerminalDestroy
================
*/
void RsTerminalDestroy(RsTerminal *term)
{
    if (term) {
        RsTerminalHistoryDestroy(term);
        RtCharsetDestroy(term->font);

        if (term->commands) {
            RsTerminalCommandDictionaryEntry *command = term->commands;

            while (command->fp) {
                RwFree(command->command);
                command->command = NULL;

                command++;
            }
            RwFree(command->command);
            command->command = NULL;

            RwFree(term->commands);
            term->commands = NULL;
        }

        RwFree(term);
        term = NULL;
    }

    return;
}

/*
================
RsTerminalCreate

Makes a terminal of width x height characters, which is off. fCol and bCol are the colours of the text and its background; with NULL
they are those of the last terminal. The screen stands right behind the RsTerminal. Returns NULL if there is no memory
================
*/
RsTerminal *RsTerminalCreate(RwInt32 width, RwInt32 height, RwRGBA *fCol, RwRGBA *bCol, RsTerminalDisplayCallBack display,
        void *data)
{
    static RwRGBA fore = { 0, 255, 255, 255 };
    static RwRGBA back = { 0, 0, 0, 0 };
    RsTerminal *term;
    RwInt32 numDefaultCommands;
    RsTerminalCommandDictionaryEntry *DefaultCommands;

    DefaultCommands = GetDefaultCommands(&numDefaultCommands);

    if (fCol) {
        fore = *fCol;
    }
    if (bCol) {
        back = *bCol;
    }
    term = RwMalloc(sizeof(RsTerminal) + width * height);

    if (!term) {
        return NULL;
    }

    term->state = RSTERMINALSTATEOFF;

    term->historyLength = 0;
    term->history = NULL;

    term->screen = (RwChar *) (term + 1);

    term->width = width;
    term->height = height;
    term->lockedLines = 0;

    term->blinkWait = 10;
    term->blinkCount = 0;

    term->cursorX = 0;
    term->cursorY = term->height - 1;

    term->display = display ? display : RsTerminalRender;
    term->displayData = data;

    RsTerminalClear(term);

    term->font = RtCharsetCreate(&fore, &back);

    {    // the block is the original's: the debug info has records for its first line and its end
        RwInt32 nW;
        RwInt32 nH;

        RsTerminalGetPixelSize(term, &nW, &nH);
        term->position = -nH;
    }

    if (!term->font) {
        RwFree(term);
        term = NULL;

        return term;
    }

    term->numCommands = numDefaultCommands;
    term->commands = RwMalloc((numDefaultCommands + 1) * sizeof(RsTerminalCommandDictionaryEntry));

    if (term->commands) {
        RwInt32 i;
        RwInt32 length;

        for (i = 0; i <= numDefaultCommands; i++) {
            term->commands[i].fp = DefaultCommands[i].fp;
            length = rwstrlen(DefaultCommands[i].command);

            term->commands[i].command = RwMalloc(length + 1);

            rwstrcpy(term->commands[i].command, DefaultCommands[i].command);
        }
    } else {
        RtCharsetDestroy(term->font);

        RwFree(term);
        term = NULL;

        return term;
    }

    return term;
}
