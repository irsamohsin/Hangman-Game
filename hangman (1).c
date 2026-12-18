/* ==========================================================================
   HANGMAN GAME - Programming Fundamentals (CSP-121) Final Project
   --------------------------------------------------------------------------
   A console word-guessing game. The player picks a level (Easy, Medium or
   Hard), then guesses a secret word one letter at a time. Every wrong guess
   draws one more part of the hanged man; 6 wrong guesses lose the game.

   Concepts used: structure, functions, file handling (scores.txt, words.txt),
                  pointers, switch, if/else, loops, arrays, strings, macros

   Files used by the program (created in the folder where it is run):
     words.txt  - the 30 secret words (created automatically if missing)
     scores.txt - one line per game played: name score level word

   Compile:  gcc hangman.c -o hangman
   Run:      ./hangman        (Windows: hangman.exe)
   ========================================================================== */

/* ---------- Header files (libraries) ---------- */
#include <stdio.h>      /* printf, fgets, FILE, fopen, fprintf, fscanf ...  */
#include <stdlib.h>     /* rand, srand, exit                                */
#include <string.h>     /* strcpy, strcmp, strlen, strcspn                  */
#include <ctype.h>      /* tolower, isalpha                                 */
#include <time.h>       /* time (used to seed the random number generator)  */

/* ---------- Macros (constants used throughout the program) ---------- */
#define MAX_WRONG 6          /* number of wrong guesses allowed            */
#define TOTAL_WORDS 30       /* total words in the list (10 per level)     */
#define WORDS_PER_LEVEL 10   /* how many words belong to one level         */

/* ---------- Structure: stores everything about one player/game ---------- */
struct Player
{
    char name[30];   /* player's name (spaces are replaced by '_' later)   */
    int score;       /* score earned in the last round                     */
    char level[10];  /* "Easy", "Medium" or "Hard"                         */
    char word[20];   /* NEW: the secret word that was played               */
};

/* ---------- Function prototypes (declarations) ---------- */
void readLine(char text[], int size);                       /* safe line input          */
int getMenuChoice();                                        /* read main menu choice    */
int chooseLevel();                                          /* read level choice        */
void drawHangman(int wrong);                                /* draw the gallows         */
void playRound(char word[], struct Player *p, int level);   /* play one game            */
void saveScore(struct Player p);                            /* write result to a file   */
void showScores();                                          /* show all saved results   */

/* NEW: function declarations for words file handling */
void createWordsFile();                                     /* make words.txt if absent */
int loadWords(char words[][20]);                            /* read words.txt into array*/

/* ==========================================================================
   main: shows the menu in a loop and calls the right function for each
   option until the player chooses Exit.
   ========================================================================== */
int main()
{
    /* CHANGED: words are now loaded from words.txt
       30 words, each up to 19 letters. Words 0-9 = Easy,
       10-19 = Medium, 20-29 = Hard. */
    char words[TOTAL_WORDS][20];

    /* Level names; index 0 = Easy, 1 = Medium, 2 = Hard */
    char levelNames[3][10] = {"Easy", "Medium", "Hard"};

    struct Player player;      /* holds the current player's information */

    int choice, index, i, level;
    int lastIndex = -1;        /* word used in the previous round (-1 = none yet) */

    srand(time(NULL));         /* seed random numbers so every run is different */

    /* NEW: create words.txt (if needed) and load the words from it */
    createWordsFile();

    /* If we could not read exactly 30 words, stop the program with an error */
    if (loadWords(words) != TOTAL_WORDS)
    {
        printf("Error loading words.txt\n");
        return 1;
    }

    /* Main menu loop: repeats until the player picks option 4 (Exit) */
    do
    {
        printf("\n=========== HANGMAN ===========\n");
        printf("1. Play\n2. Scores\n3. Instructions\n4. Exit\n");
        printf("Type a number or the word (e.g. 1 or play): ");

        choice = getMenuChoice();   /* returns 1-4, or 0 if invalid */

        switch (choice)
        {
            case 1:   /* ---------- PLAY ---------- */

                /* Ask for the player's name */
                printf("Enter your name: ");
                readLine(player.name, 30);

                /* Replace spaces with '_' because a space in the name
                   would break reading scores.txt later */
                for (i = 0; player.name[i] != '\0'; i++)
                {
                    if (player.name[i] == ' ')
                        player.name[i] = '_';
                }

                level = chooseLevel();                      /* 1 = Easy, 2 = Medium, 3 = Hard */

                strcpy(player.level, levelNames[level - 1]); /* store level name in the structure */

                /* Pick a random word from the chosen level only:
                   (level - 1) * 10 is the first word of that level,
                   rand() % 10 adds a random position 0-9 inside it. */
                index = (level - 1) * WORDS_PER_LEVEL
                        + rand() % WORDS_PER_LEVEL;

                /* Do not repeat the word used in the previous round */
                while (index == lastIndex)
                {
                    index = (level - 1) * WORDS_PER_LEVEL
                            + rand() % WORDS_PER_LEVEL;
                }

                lastIndex = index;     /* remember this word for next time */

                /* NEW: store selected word in player structure
                   (so it can be saved in scores.txt) */
                strcpy(player.word, words[index]);

                /* Play the round; &player passes the address so that
                   playRound can store the score inside 'player' */
                playRound(words[index], &player, level);

                saveScore(player);     /* save name, score, level and word */

                break;

            case 2:   /* ---------- SCORES ---------- */

                showScores();

                break;

            case 3:   /* ---------- INSTRUCTIONS ---------- */

                printf("\nGuess the secret word one letter at a time.\n");
                printf("Each wrong guess draws a part of the hanged man.\n");
                printf("You can make %d wrong guesses. Fewer mistakes = higher score.\n", MAX_WRONG);
                printf("Choose a level before each game: Easy, Medium or Hard.\n");
                printf("Harder levels use longer, trickier words and give more points\n");
                printf("(Easy x1, Medium x2, Hard x3).\n");

                break;

            case 4:   /* ---------- EXIT ---------- */

                printf("Goodbye!\n");

                break;

            default:  /* anything else (choice == 0) */

                printf("Invalid choice. Please try again.\n");
        }

    } while (choice != 4);

    return 0;   /* 0 = program finished normally */
}

/* ==========================================================================
   readLine: reads one line of text safely with fgets (works with spaces and
   does not overflow the array, unlike scanf("%s")).
     text - array that receives the text
     size - maximum number of characters to store (including '\0')
   ========================================================================== */
void readLine(char text[], int size)
{
    /* fgets returns NULL when there is no more input (e.g. Ctrl+D / Ctrl+Z) */
    if (fgets(text, size, stdin) == NULL)
        exit(0);    /* input ended, so close the program */

    /* Remove the Enter key (\n, or \r\n on Windows) from the end of the text
       by putting the end-of-string mark '\0' at its position */
    text[strcspn(text, "\r\n")] = '\0';
}

/* ==========================================================================
   getMenuChoice: reads the main-menu input as text so both the number and
   the word work ("1" or "play"). Returns 1-4, or 0 if the input is invalid.
   ========================================================================== */
int getMenuChoice()
{
    char input[30];
    int i;

    readLine(input, 30);

    /* Convert every character to lower case so "PLAY" = "play" */
    for (i = 0; input[i] != '\0'; i++)
        input[i] = tolower(input[i]);

    /* strcmp returns 0 when the two strings are equal */
    if (strcmp(input, "1") == 0 || strcmp(input, "play") == 0)
        return 1;

    else if (strcmp(input, "2") == 0 || strcmp(input, "scores") == 0)
        return 2;

    else if (strcmp(input, "3") == 0 || strcmp(input, "instructions") == 0)
        return 3;

    else if (strcmp(input, "4") == 0 || strcmp(input, "exit") == 0)
        return 4;

    return 0;   /* not a valid option */
}

/* ==========================================================================
   chooseLevel: shows the level menu and keeps asking until the answer is
   valid ("1" or "easy", "2" or "medium", "3" or "hard").
   Returns 1 (Easy), 2 (Medium) or 3 (Hard).
   ========================================================================== */
int chooseLevel()
{
    char input[30];
    int i, level = 0;      /* level stays 0 until a valid answer is given */

    while (level == 0)
    {
        printf("\nChoose a level:\n");
        printf("1. Easy   (short and simple words)\n");
        printf("2. Medium (longer words)\n");
        printf("3. Hard   (very long and tricky words)\n");
        printf("Type a number or the word (e.g. 1 or easy): ");

        readLine(input, 30);

        /* Make the answer lower case so "HARD" = "hard" */
        for (i = 0; input[i] != '\0'; i++)
            input[i] = tolower(input[i]);

        if (strcmp(input, "1") == 0 || strcmp(input, "easy") == 0)
            level = 1;

        else if (strcmp(input, "2") == 0 || strcmp(input, "medium") == 0)
            level = 2;

        else if (strcmp(input, "3") == 0 || strcmp(input, "hard") == 0)
            level = 3;

        else
            printf("Invalid level. Please try again.\n");   /* loop repeats */
    }

    return level;
}

/* ==========================================================================
   drawHangman: prints the gallows and the hanged man.
     wrong - number of wrong guesses so far (0-6). One more body part
             appears for each wrong guess: head, body, left arm, right arm,
             left leg, right leg.
   ========================================================================== */
void drawHangman(int wrong)
{
    /* Every body part starts as a blank space (not drawn yet) */
    char head = ' ', body = ' ';
    char lArm = ' ', rArm = ' ';
    char lLeg = ' ', rLeg = ' ';

    /* Reveal the parts one by one as 'wrong' increases */
    if (wrong >= 1) head = 'O';
    if (wrong >= 2) body = '|';
    if (wrong >= 3) lArm = '/';
    if (wrong >= 4) rArm = '\\';   /* '\\' is how a single backslash is written in C */
    if (wrong >= 5) lLeg = '/';
    if (wrong >= 6) rLeg = '\\';

    /* Print the gallows with the body parts in their positions */
    printf("\n  +---+\n  |   |\n");
    printf("  %c   |\n", head);
    printf(" %c%c%c  |\n", lArm, body, rArm);
    printf(" %c %c  |\n", lLeg, rLeg);
    printf("      |\n=========\n");
}

/* ==========================================================================
   playRound: plays one complete game.
     word  - the secret word
     p     - POINTER to the player, so the score is stored in the player
             variable that belongs to main (p->score is the same as
             (*p).score)
     level - 1, 2 or 3; used as the score multiplier
   ========================================================================== */
void playRound(char word[], struct Player *p, int level)
{
    /* guessed = what the player sees, e.g. "mo__e" (shown with spaces);
       input   = the text typed by the player;
       letter  = the first character of that text */
    char guessed[20], input[10], letter;

    int used[26] = {0};          /* used[0] is 'a', used[1] is 'b' ... 1 = already tried */
    int len = strlen(word);      /* number of letters in the secret word */
    int wrong = 0, found, i;     /* wrong = wrong guesses so far, found = letter in word? */

    /* Start with all blanks: one '_' for every letter of the word */
    for (i = 0; i < len; i++)
        guessed[i] = '_';

    guessed[len] = '\0';         /* end of string mark */

    printf("\nLevel: %s", p->level);

    /* Keep playing while the player has lives left AND the word is not
       complete yet (guessed is equal to word only when all letters are found) */
    while (wrong < MAX_WRONG && strcmp(guessed, word) != 0)
    {
        drawHangman(wrong);      /* show the current hangman */

        /* Show the word with the letters found so far */
        printf("\nWord: ");

        for (i = 0; i < len; i++)
            printf("%c ", guessed[i]);

        printf("\nWrong guesses left: %d", MAX_WRONG - wrong);

        printf("\nEnter a letter: ");

        readLine(input, 10);

        letter = tolower(input[0]);    /* only the first character counts, upper case is allowed */

        if (!isalpha(letter))                  /* not A-Z / a-z (number, symbol or empty) */
            printf("Please enter a letter only.\n");

        else if (used[letter - 'a'] == 1)      /* letter - 'a' gives its position 0-25 */
            printf("You already tried '%c'.\n", letter);

        else
        {
            used[letter - 'a'] = 1;            /* remember this letter */

            found = 0;                         /* assume it is not in the word */

            /* Check every position of the word; reveal all matches */
            for (i = 0; i < len; i++)
            {
                if (word[i] == letter)
                {
                    guessed[i] = letter;
                    found = 1;
                }
            }

            if (found == 1)
                printf("Good guess!\n");

            else
            {
                printf("Wrong guess!\n");
                wrong++;                       /* one more body part is drawn */
            }
        }
    }

    /* The loop is over, so show the final hangman */
    drawHangman(wrong);

    if (strcmp(guessed, word) == 0)            /* the word was completed: WIN */
    {
        /* Score = (10 points per letter + 5 points per life left) x level
           (Easy x1, Medium x2, Hard x3) */
        p->score = (len * 10 +
                   (MAX_WRONG - wrong) * 5) * level;

        printf("\nYOU WON! The word was: %s\n", word);
    }

    else                                       /* lives finished: LOSS */
    {
        p->score = 0;

        printf("\nYOU LOST! The word was: %s\n", word);
    }

    printf("Your score: %d\n", p->score);
}

/* ==========================================================================
   saveScore: FILE HANDLING - adds the result of the game to scores.txt.
   Mode "a" (append) adds to the end of the file without erasing old scores.
   Each line looks like:  Irsa_Mohsin 75 Easy mouse
   ========================================================================== */
void saveScore(struct Player p)
{
    FILE *fp = fopen("scores.txt", "a");    /* open the file for appending */

    /* fopen returns NULL if the file could not be opened */
    if (fp == NULL)
    {
        printf("Error: could not save score.\n");
        return;
    }

    /* CHANGED: added p.word */
    fprintf(fp, "%s %d %s %s\n",
            p.name, p.score, p.level, p.word);

    fclose(fp);    /* always close the file so the data is really saved */

    printf("Score and word saved to scores.txt\n");
}

/* ==========================================================================
   showScores: FILE HANDLING - reads scores.txt and prints every record in a
   table. Each line is read as text first and then split with sscanf, so
   older lines saved without a level or word still show ("-" is printed for
   the missing parts).
   ========================================================================== */
void showScores()
{
    FILE *fp = fopen("scores.txt", "r");    /* open the file for reading */

    struct Player p;       /* temporary variable to hold one record */

    char line[150];        /* one line of the file */
    int count;             /* how many values sscanf managed to read */

    /* No file means no game has been played yet */
    if (fp == NULL)
    {
        printf("\nNo scores yet. Play a game first!\n");
        return;
    }

    printf("\n--- SAVED SCORES ---\n");

    /* Table heading: %-15s means "left aligned, 15 characters wide" */
    printf("%-15s %-8s %-10s %s\n",
           "Name", "Score", "Level", "Word");

    /* Read the file line by line until the end (fgets returns NULL) */
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        strcpy(p.level, "-");    /* default values in case the line   */
        strcpy(p.word, "-");     /* does not contain a level or word  */

        /* CHANGED: also reads the played word */
        count = sscanf(line, "%29s %d %9s %19s",
                       p.name, &p.score, p.level, p.word);

        /* Show the record only if at least a name and a score were found */
        if (count >= 2)
        {
            printf("%-15s %-8d %-10s %s\n",
                   p.name, p.score, p.level, p.word);
        }
    }

    fclose(fp);
}

/* ========== NEW FUNCTIONS: WORDS FILE HANDLING ========== */

/* ==========================================================================
   createWordsFile: makes words.txt with the 30 default words, but only if
   the file does not exist yet. An existing file is never overwritten, so the
   words can be edited by hand (keep exactly 30 words, 10 per level).
   ========================================================================== */
void createWordsFile()
{
    FILE *fp = fopen("words.txt", "r");    /* try to open it for reading */

    /* If it opened, the file already exists: close it and do nothing */
    if (fp != NULL)
    {
        fclose(fp);
        return;
    }

    /* Default word list: the first 10 are Easy, the next 10 Medium and
       the last 10 Hard */
    char defaultWords[TOTAL_WORDS][20] = {
        "code", "loop", "data", "byte", "file",
        "text", "disk", "mouse", "input", "print",

        "computer", "program", "keyboard", "function", "structure",
        "pointer", "variable", "library", "compiler", "algorithm",

        "hexadecimal", "polymorphism", "preprocessor", "dereference",
        "initialization", "multidimensional", "encapsulation",
        "pseudocode", "typecasting", "synchronize"
    };

    fp = fopen("words.txt", "w");    /* "w" creates the file (or empties it) */

    if (fp == NULL)
    {
        printf("Error creating words.txt\n");
        return;
    }

    int i;

    /* Write one word per line */
    for (i = 0; i < TOTAL_WORDS; i++)
    {
        fprintf(fp, "%s\n", defaultWords[i]);
    }

    fclose(fp);

    printf("words.txt created successfully!\n");
}

/* ==========================================================================
   loadWords: reads the words from words.txt into the 'words' array.
   Returns how many words were read (main expects exactly TOTAL_WORDS).
   %19s limits each word to 19 letters, so the array can never overflow.
   ========================================================================== */
int loadWords(char words[][20])
{
    FILE *fp = fopen("words.txt", "r");

    int i = 0;       /* number of words read so far */

    if (fp == NULL)
        return 0;    /* file missing: zero words loaded */

    /* Stop at 30 words or at the end of the file (fscanf returns 1 when
       it has read one word successfully) */
    while (i < TOTAL_WORDS &&
           fscanf(fp, "%19s", words[i]) == 1)
    {
        i++;
    }

    fclose(fp);

    return i;
}