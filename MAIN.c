/*
 * Project Title: Library Book Tracking + Wishlist + Genre Suggestion System
 * Student Name : [Your Name]
 * Register No  : [Your Reg No]
 *
 * Concepts Used: structs, file I/O, functions, switch/case, input validation,
 *                arrays of structs, string matching, genre-based filtering
 *
 * Compatible   : GCC (local) + Emscripten WebAssembly (browser)
 *
 * NEW FEATURES:
 *   7. Reading Wishlist  – add/view/remove books you want to read
 *   8. Genre Suggestions – browse curated recommendations by genre
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ============================================================
   CONSTANTS
   ============================================================ */
#define MAX_BOOKS      100
#define MAX_WISHLIST    50
#define MAX_GENRE_BOOKS  4   /* suggestions per genre */
#define MAX_GENRES       8
#define FILE_NAME       "books.txt"
#define WISH_FILE       "wishlist.txt"
#define BUF              256

/* ============================================================
   STRUCTURE DEFINITIONS
   ============================================================ */

/* Represents a library book */
struct Book {
    char bookID[20];        /* Unique identifier e.g. B001         */
    char title[100];        /* Book title                          */
    char author[80];        /* Author name                         */
    char genre[40];         /* Genre / category                    */
    int  isIssued;          /* 0 = available, 1 = on loan          */
    char issuedTo[20];      /* Student reg no (blank if available) */
};

/* Represents a wishlist entry */
struct WishEntry {
    int  wishID;            /* Auto-incremented ID                 */
    char title[100];        /* Book title                          */
    char author[80];        /* Author                              */
    char genre[40];         /* Genre                               */
};

/* Represents a genre suggestion (static/curated) */
struct Suggestion {
    char title[100];
    char author[80];
    char desc[200];         /* Short description                   */
    char rating[8];         /* e.g. "4.5/5"                        */
};

/* ============================================================
   GENRE SUGGESTION DATABASE  (8 genres × 4 books)
   ============================================================ */
static const char GENRE_NAMES[MAX_GENRES][40] = {
    "Fiction", "Science", "History", "Mystery",
    "Poetry",  "Philosophy", "Technology", "Drama"
};

static const struct Suggestion GENRE_BOOKS[MAX_GENRES][MAX_GENRE_BOOKS] = {
    /* ── Fiction ── */
    {
        {"One Hundred Years of Solitude","Garcia Marquez","Multigenerational saga — magical realism at its finest.","5/5"},
        {"The Name of the Rose",         "Umberto Eco",   "A monk investigates mysterious deaths in a medieval abbey.","4/5"},
        {"Beloved",                      "Toni Morrison", "Haunting tale of slavery's aftermath and memory.","5/5"},
        {"Midnight's Children",          "Salman Rushdie","Born at India's independence, Saleem's life mirrors his nation.","4.5/5"},
    },
    /* ── Science ── */
    {
        {"A Brief History of Time",        "Stephen Hawking","Universe origins explained for general readers.","5/5"},
        {"The Selfish Gene",               "Richard Dawkins","Evolution reframed through the lens of the gene.","4.5/5"},
        {"Sapiens",                        "Yuval Harari",  "Humankind from the Stone Age to the present.","5/5"},
        {"The Structure of Sci. Revolutions","Thomas Kuhn", "Science progresses through paradigm shifts.","4/5"},
    },
    /* ── History ── */
    {
        {"The Guns of August",   "Barbara Tuchman","Opening weeks of WWI — masterful narrative history.","5/5"},
        {"Annihilation of Caste","B.R. Ambedkar",  "Searing critique of caste discrimination in India.","5/5"},
        {"The Silk Roads",       "Peter Frankopan","Bold retelling of world history centred on the East.","4.5/5"},
        {"Churchill: A Life",    "Martin Gilbert", "Definitive biography of the 20th century's icon.","4/5"},
    },
    /* ── Mystery ── */
    {
        {"And Then There Were None","Agatha Christie","Ten strangers on an island die one by one.","5/5"},
        {"The Big Sleep",           "Raymond Chandler","Marlowe navigates the seedy underworld of LA.","4.5/5"},
        {"In the Woods",            "Tana French",   "Murder linked to a decades-old disappearance in Ireland.","4/5"},
        {"The Girl with Dragon Tattoo","Stieg Larsson","Journalist and hacker investigate a 40-year-old case.","4/5"},
    },
    /* ── Poetry ── */
    {
        {"Gitanjali",        "Rabindranath Tagore","Song offerings — Nobel Prize-winning lyrical prose.","5/5"},
        {"Leaves of Grass",  "Walt Whitman",       "Revolutionary collection celebrating democracy and nature.","5/5"},
        {"Selected Poems",   "Pablo Neruda",       "Passionate odes and elegies from Chile's greatest poet.","4.5/5"},
        {"Ariel",            "Sylvia Plath",       "Intensely personal poems from the final months of her life.","5/5"},
    },
    /* ── Philosophy ── */
    {
        {"Meditations",           "Marcus Aurelius","Private notes of a Roman emperor — stoic timeless manual.","5/5"},
        {"Thus Spoke Zarathustra","Nietzsche",      "The Uebermensch and will to power.","4.5/5"},
        {"Being and Nothingness", "Jean-Paul Sartre","Founding text of existentialist philosophy.","4/5"},
        {"The Republic",          "Plato",          "Socratic dialogues on justice and the ideal state.","5/5"},
    },
    /* ── Technology ── */
    {
        {"The Pragmatic Programmer","Hunt & Thomas","Classic guide to software craftsmanship.","5/5"},
        {"Clean Code",              "Robert C. Martin","Principles for writing clean, maintainable software.","4.5/5"},
        {"Goedel, Escher, Bach",    "Douglas Hofstadter","Pulitzer-winning exploration of consciousness and math.","5/5"},
        {"The Innovators",          "Walter Isaacson","How hackers and geeks created the digital revolution.","4/5"},
    },
    /* ── Drama ── */
    {
        {"Hamlet",              "Shakespeare",    "The prince of Denmark wrestles with duty and revenge.","5/5"},
        {"A Raisin in the Sun", "L. Hansberry",  "A Black Chicago family confronts prejudice and dreams.","5/5"},
        {"Death of a Salesman", "Arthur Miller",  "Tragedy of Willy Loman, destroyed by the American Dream.","5/5"},
        {"Waiting for Godot",   "Samuel Beckett", "Two men wait endlessly — absurdism defined.","4.5/5"},
    },
};

/* ============================================================
   GLOBAL DATA
   ============================================================ */
struct Book      books[MAX_BOOKS];
int              totalBooks   = 0;

struct WishEntry wishlist[MAX_WISHLIST];
int              totalWish    = 0;
int              nextWishID   = 1;

/* ============================================================
   HELPER: readLine  — strips trailing newline
   ============================================================ */
void readLine(char *buf, int len) {
    if (fgets(buf, len, stdin) != NULL)
        buf[strcspn(buf, "\n")] = '\0';
    else
        buf[0] = '\0';
}

/* ============================================================
   HELPER: readInt
   ============================================================ */
int readInt(int *out) {
    char buf[BUF];
    readLine(buf, BUF);
    return sscanf(buf, "%d", out) == 1;
}

/* ============================================================
   HELPER: isValidName  — non-empty, no digits
   ============================================================ */
int isValidName(const char *s) {
    if (!s || s[0] == '\0') return 0;
    for (int i = 0; s[i]; i++)
        if (isdigit((unsigned char)s[i])) return 0;
    return 1;
}

/* ============================================================
   FILE I/O
   ============================================================ */
void loadBooksFromFile(void) {
    FILE *fp = fopen(FILE_NAME, "r");
    if (!fp) return;
    totalBooks = 0;
    while (totalBooks < MAX_BOOKS &&
           fscanf(fp, "%19[^,],%99[^,],%79[^,],%39[^,],%d,%19[^\n]\n",
                  books[totalBooks].bookID,
                  books[totalBooks].title,
                  books[totalBooks].author,
                  books[totalBooks].genre,
                  &books[totalBooks].isIssued,
                  books[totalBooks].issuedTo) == 6) {
        totalBooks++;
    }
    fclose(fp);
    printf("[Info] Loaded %d book record(s).\n", totalBooks);
}

void saveBooksToFile(void) {
    FILE *fp = fopen(FILE_NAME, "w");
    if (!fp) { printf("[Error] Could not save books file.\n"); return; }
    for (int i = 0; i < totalBooks; i++) {
        fprintf(fp, "%s,%s,%s,%s,%d,%s\n",
                books[i].bookID, books[i].title, books[i].author,
                books[i].genre,  books[i].isIssued, books[i].issuedTo);
    }
    fclose(fp);
}

void loadWishlistFromFile(void) {
    FILE *fp = fopen(WISH_FILE, "r");
    if (!fp) return;
    totalWish = 0;
    while (totalWish < MAX_WISHLIST &&
           fscanf(fp, "%d,%99[^,],%79[^,],%39[^\n]\n",
                  &wishlist[totalWish].wishID,
                  wishlist[totalWish].title,
                  wishlist[totalWish].author,
                  wishlist[totalWish].genre) == 4) {
        if (wishlist[totalWish].wishID >= nextWishID)
            nextWishID = wishlist[totalWish].wishID + 1;
        totalWish++;
    }
    fclose(fp);
    printf("[Info] Loaded %d wishlist entry/entries.\n", totalWish);
}

void saveWishlistToFile(void) {
    FILE *fp = fopen(WISH_FILE, "w");
    if (!fp) { printf("[Error] Could not save wishlist file.\n"); return; }
    for (int i = 0; i < totalWish; i++) {
        fprintf(fp, "%d,%s,%s,%s\n",
                wishlist[i].wishID, wishlist[i].title,
                wishlist[i].author, wishlist[i].genre);
    }
    fclose(fp);
}

/* ============================================================
   FUNCTION PROTOTYPES
   ============================================================ */
void showMenu(void);
void addBook(void);
void issueBook(void);
void returnBook(void);
void searchBook(void);
void viewIssuedBooks(void);
void viewAllBooks(void);
void manageWishlist(void);
void genreSuggestions(void);
void printBookRow(const struct Book *b, int showIssuedTo);

/* ============================================================
   MAIN
   ============================================================ */
int main(void) {
    int choice;

    loadBooksFromFile();
    loadWishlistFromFile();

    printf("\n========================================\n");
    printf("   LIBRARY BOOK TRACKING SYSTEM\n");
    printf("   + Wishlist  +  Genre Suggestions\n");
    printf("========================================\n");

    do {
        showMenu();
        printf("Enter choice: ");
        fflush(stdout);

        if (!readInt(&choice)) {
            printf("[Error] Invalid input. Please enter a number.\n");
            continue;
        }

        switch (choice) {
            case 1: addBook();          break;
            case 2: issueBook();        break;
            case 3: returnBook();       break;
            case 4: searchBook();       break;
            case 5: viewIssuedBooks();  break;
            case 6: viewAllBooks();     break;
            case 7: manageWishlist();   break;
            case 8: genreSuggestions(); break;
            case 0: printf("\nGoodbye! Happy reading.\n"); break;
            default: printf("[Error] Invalid choice. Enter 0-8.\n");
        }
    } while (choice != 0);

    return 0;
}

/* ============================================================
   showMenu
   ============================================================ */
void showMenu(void) {
    printf("\n--- MAIN MENU ---\n");
    printf("1. Add New Book\n");
    printf("2. Issue Book to Student\n");
    printf("3. Return Book\n");
    printf("4. Search Book (ID or Title)\n");
    printf("5. View Issued Books\n");
    printf("6. View All Books\n");
    printf("7. Reading Wishlist  [%d saved]\n", totalWish);
    printf("8. Book Suggestions by Genre\n");
    printf("0. Exit\n");
}

/* ============================================================
   addBook
   ============================================================ */
void addBook(void) {
    if (totalBooks >= MAX_BOOKS) {
        printf("[Error] Collection is full (%d books).\n", MAX_BOOKS);
        return;
    }

    struct Book b;
    memset(&b, 0, sizeof(b));
    char buf[BUF];

    printf("Enter Book ID (e.g. B001): ");
    fflush(stdout);
    readLine(buf, BUF);
    if (!buf[0]) { printf("[Error] Book ID cannot be empty.\n"); return; }

    /* Check duplicate */
    for (int i = 0; i < totalBooks; i++) {
        if (strcasecmp(books[i].bookID, buf) == 0) {
            printf("[Error] Book ID \"%s\" already exists.\n", buf);
            return;
        }
    }
    strncpy(b.bookID, buf, sizeof(b.bookID) - 1);

    printf("Enter Title: ");
    fflush(stdout);
    readLine(buf, BUF);
    if (!buf[0]) { printf("[Error] Title cannot be empty.\n"); return; }
    strncpy(b.title, buf, sizeof(b.title) - 1);

    printf("Enter Author: ");
    fflush(stdout);
    readLine(buf, BUF);
    if (!isValidName(buf)) { printf("[Error] Author name invalid (empty or contains digits).\n"); return; }
    strncpy(b.author, buf, sizeof(b.author) - 1);

    printf("Enter Genre (e.g. Fiction, Science, History …): ");
    fflush(stdout);
    readLine(buf, BUF);
    strncpy(b.genre, buf[0] ? buf : "General", sizeof(b.genre) - 1);

    b.isIssued = 0;
    b.issuedTo[0] = '\0';

    books[totalBooks++] = b;
    saveBooksToFile();

    printf("\n=== BOOK ADDED ===\n");
    printf("ID     : %s\n", b.bookID);
    printf("Title  : %s\n", b.title);
    printf("Author : %s\n", b.author);
    printf("Genre  : %s\n", b.genre);
    printf("Status : Available\n");
    printf("==================\n");
}

/* ============================================================
   issueBook
   ============================================================ */
void issueBook(void) {
    char buf[BUF];
    printf("Enter Book ID to issue: ");
    fflush(stdout);
    readLine(buf, BUF);

    for (int i = 0; i < totalBooks; i++) {
        if (strcasecmp(books[i].bookID, buf) == 0) {
            if (books[i].isIssued) {
                printf("[Error] \"%s\" is already on loan to student %s.\n",
                       books[i].title, books[i].issuedTo);
                return;
            }
            printf("Enter Student Register Number: ");
            fflush(stdout);
            readLine(buf, BUF);
            if (!buf[0]) { printf("[Error] Register number cannot be empty.\n"); return; }

            books[i].isIssued = 1;
            strncpy(books[i].issuedTo, buf, sizeof(books[i].issuedTo) - 1);
            saveBooksToFile();

            printf("[Success] \"%s\" issued to student %s.\n",
                   books[i].title, books[i].issuedTo);
            return;
        }
    }
    printf("[Error] No book found with ID \"%s\".\n", buf);
}

/* ============================================================
   returnBook
   ============================================================ */
void returnBook(void) {
    char buf[BUF];
    printf("Enter Book ID to return: ");
    fflush(stdout);
    readLine(buf, BUF);

    for (int i = 0; i < totalBooks; i++) {
        if (strcasecmp(books[i].bookID, buf) == 0) {
            if (!books[i].isIssued) {
                printf("[Error] \"%s\" is not currently on loan.\n", books[i].title);
                return;
            }
            printf("[Success] \"%s\" returned by student %s. Now available.\n",
                   books[i].title, books[i].issuedTo);
            books[i].isIssued = 0;
            books[i].issuedTo[0] = '\0';
            saveBooksToFile();
            return;
        }
    }
    printf("[Error] No book found with ID \"%s\".\n", buf);
}

/* ============================================================
   searchBook
   ============================================================ */
void searchBook(void) {
    int choice;
    printf("Search by: 1) Book ID   2) Title keyword\nChoice: ");
    fflush(stdout);
    if (!readInt(&choice) || (choice != 1 && choice != 2)) {
        printf("[Error] Enter 1 or 2.\n"); return;
    }

    char buf[BUF];
    if (choice == 1) {
        printf("Enter Book ID: ");
        fflush(stdout);
        readLine(buf, BUF);
        for (int i = 0; i < totalBooks; i++) {
            if (strcasecmp(books[i].bookID, buf) == 0) {
                printf("\n--- BOOK FOUND ---\n");
                printBookRow(&books[i], 1);
                return;
            }
        }
        printf("[Error] No book found with ID \"%s\".\n", buf);
    } else {
        printf("Enter title keyword: ");
        fflush(stdout);
        readLine(buf, BUF);
        /* lowercase the keyword for case-insensitive compare */
        char kw[BUF];
        strncpy(kw, buf, BUF - 1);
        for (int k = 0; kw[k]; k++) kw[k] = tolower((unsigned char)kw[k]);

        int found = 0;
        for (int i = 0; i < totalBooks; i++) {
            char low[100];
            strncpy(low, books[i].title, 99);
            for (int k = 0; low[k]; k++) low[k] = tolower((unsigned char)low[k]);
            if (strstr(low, kw)) {
                if (!found) printf("\n--- SEARCH RESULTS ---\n");
                printBookRow(&books[i], 0);
                found++;
            }
        }
        if (!found) printf("[Error] No books found matching \"%s\".\n", buf);
        else printf("[Info] %d result(s) found.\n", found);
    }
}

/* ============================================================
   printBookRow  — formatted single-book summary
   ============================================================ */
void printBookRow(const struct Book *b, int showIssuedTo) {
    printf("  ID     : %s\n",   b->bookID);
    printf("  Title  : %s\n",   b->title);
    printf("  Author : %s\n",   b->author);
    printf("  Genre  : %s\n",   b->genre);
    printf("  Status : %s\n",   b->isIssued ? "On Loan" : "Available");
    if (showIssuedTo && b->isIssued)
        printf("  Issued to : %s\n", b->issuedTo);
    printf("  ---------------\n");
}

/* ============================================================
   viewIssuedBooks
   ============================================================ */
void viewIssuedBooks(void) {
    printf("\n--- CURRENTLY ISSUED BOOKS ---\n");
    int count = 0;
    for (int i = 0; i < totalBooks; i++) {
        if (books[i].isIssued) {
            printBookRow(&books[i], 1);
            count++;
        }
    }
    if (!count) printf("[Info] No books are currently on loan.\n");
    else printf("[Info] Total on loan: %d\n", count);
}

/* ============================================================
   viewAllBooks
   ============================================================ */
void viewAllBooks(void) {
    printf("\n--- ALL BOOKS (%d) ---\n", totalBooks);
    if (!totalBooks) { printf("[Info] Catalogue is empty. Add books using Option 1.\n"); return; }
    for (int i = 0; i < totalBooks; i++)
        printBookRow(&books[i], 0);
}

/* ============================================================
   ★ NEW: manageWishlist  (Option 7)
   ============================================================ */
void manageWishlist(void) {
    int choice;
    printf("\n--- READING WISHLIST (%d / %d) ---\n", totalWish, MAX_WISHLIST);
    printf("1. View all wishlist entries\n");
    printf("2. Add a book manually to wishlist\n");
    printf("3. Remove a book from wishlist\n");
    printf("0. Back to main menu\n");
    printf("Choice: ");
    fflush(stdout);

    if (!readInt(&choice)) { printf("[Error] Invalid input.\n"); return; }

    if (choice == 0) return;

    /* ── VIEW ── */
    if (choice == 1) {
        if (!totalWish) {
            printf("[Info] Your wishlist is empty.\n");
            printf("       Use Genre Suggestions (Option 8) to discover titles!\n");
            return;
        }
        printf("\n  %-4s  %-35s %-25s %s\n", "#ID", "Title", "Author", "Genre");
        printf("  %-4s  %-35s %-25s %s\n", "---", "-----", "------", "-----");
        for (int i = 0; i < totalWish; i++) {
            printf("  #%-3d  %-35s %-25s %s\n",
                   wishlist[i].wishID,
                   wishlist[i].title,
                   wishlist[i].author,
                   wishlist[i].genre);
        }
        printf("\n[Info] %d book(s) in wishlist.\n", totalWish);
        return;
    }

    /* ── ADD MANUALLY ── */
    if (choice == 2) {
        if (totalWish >= MAX_WISHLIST) {
            printf("[Error] Wishlist is full (%d entries).\n", MAX_WISHLIST);
            return;
        }
        char buf[BUF];
        struct WishEntry w;
        memset(&w, 0, sizeof(w));

        printf("Enter Book Title: ");
        fflush(stdout);
        readLine(buf, BUF);
        if (!buf[0]) { printf("[Error] Title cannot be empty.\n"); return; }

        /* Prevent duplicate */
        for (int i = 0; i < totalWish; i++) {
            if (strcasecmp(wishlist[i].title, buf) == 0) {
                printf("[Info] \"%s\" is already in your wishlist.\n", buf);
                return;
            }
        }
        strncpy(w.title, buf, sizeof(w.title) - 1);

        printf("Enter Author: ");
        fflush(stdout);
        readLine(buf, BUF);
        strncpy(w.author, buf[0] ? buf : "Unknown", sizeof(w.author) - 1);

        printf("Enter Genre: ");
        fflush(stdout);
        readLine(buf, BUF);
        strncpy(w.genre, buf[0] ? buf : "General", sizeof(w.genre) - 1);

        w.wishID = nextWishID++;
        wishlist[totalWish++] = w;
        saveWishlistToFile();

        printf("[Success] \"%s\" added to wishlist! (#%d)\n", w.title, w.wishID);
        return;
    }

    /* ── REMOVE ── */
    if (choice == 3) {
        if (!totalWish) { printf("[Info] Wishlist is already empty.\n"); return; }

        /* First show list */
        for (int i = 0; i < totalWish; i++)
            printf("  #%-3d  %s  —  %s\n",
                   wishlist[i].wishID, wishlist[i].title, wishlist[i].author);

        int id;
        printf("Enter Wishlist ID # to remove: ");
        fflush(stdout);
        if (!readInt(&id)) { printf("[Error] Invalid input.\n"); return; }

        for (int i = 0; i < totalWish; i++) {
            if (wishlist[i].wishID == id) {
                printf("[Success] \"%s\" removed from wishlist.\n", wishlist[i].title);
                /* Shift remaining entries left */
                for (int j = i; j < totalWish - 1; j++)
                    wishlist[j] = wishlist[j + 1];
                totalWish--;
                saveWishlistToFile();
                return;
            }
        }
        printf("[Error] No wishlist entry with ID #%d.\n", id);
        return;
    }

    printf("[Error] Invalid choice.\n");
}

/* ============================================================
   ★ NEW: genreSuggestions  (Option 8)
   ============================================================ */
void genreSuggestions(void) {
    printf("\n--- BOOK SUGGESTIONS BY GENRE ---\n");
    for (int g = 0; g < MAX_GENRES; g++)
        printf("  %d. %s\n", g + 1, GENRE_NAMES[g]);
    printf("  0. Back\n");
    printf("Select genre (1-%d): ", MAX_GENRES);
    fflush(stdout);

    int choice;
    if (!readInt(&choice)) { printf("[Error] Invalid input.\n"); return; }
    if (choice == 0) return;
    if (choice < 1 || choice > MAX_GENRES) {
        printf("[Error] Enter 1-%d.\n", MAX_GENRES);
        return;
    }

    int g = choice - 1;
    printf("\n=== %s Recommendations ===\n", GENRE_NAMES[g]);

    for (int b = 0; b < MAX_GENRE_BOOKS; b++) {
        const struct Suggestion *s = &GENRE_BOOKS[g][b];
        printf("\n  %d. \"%s\"\n", b + 1, s->title);
        printf("     Author : %s\n",    s->author);
        printf("     About  : %s\n",    s->desc);
        printf("     Rating : %s\n",    s->rating);
    }

    /* Offer to add any suggestion to wishlist */
    printf("\nWould you like to add one to your wishlist? (1-%d, or 0 to skip): ",
           MAX_GENRE_BOOKS);
    fflush(stdout);

    int pick;
    if (!readInt(&pick) || pick == 0) return;
    if (pick < 1 || pick > MAX_GENRE_BOOKS) {
        printf("[Error] Invalid selection.\n"); return;
    }

    if (totalWish >= MAX_WISHLIST) {
        printf("[Error] Wishlist is full.\n"); return;
    }

    const struct Suggestion *chosen = &GENRE_BOOKS[g][pick - 1];

    /* Prevent duplicate */
    for (int i = 0; i < totalWish; i++) {
        if (strcasecmp(wishlist[i].title, chosen->title) == 0) {
            printf("[Info] \"%s\" is already in your wishlist.\n", chosen->title);
            return;
        }
    }

    struct WishEntry w;
    w.wishID = nextWishID++;
    strncpy(w.title,  chosen->title,       sizeof(w.title)  - 1);
    strncpy(w.author, chosen->author,      sizeof(w.author) - 1);
    strncpy(w.genre,  GENRE_NAMES[g],      sizeof(w.genre)  - 1);

    wishlist[totalWish++] = w;
    saveWishlistToFile();

    printf("[Success] \"%s\" added to wishlist! (Wishlist ID #%d)\n",
           w.title, w.wishID);
}

/*
 * ============================================================
 * COMPILE INSTRUCTIONS
 * ============================================================
 *
 * ── Local GCC ──
 *   gcc -o library main.c && ./library
 *
 * ── Emscripten (WebAssembly) ──
 *   emcc main.c -o index.js \
 *        -s ASYNCIFY=1 \
 *        -s EXIT_RUNTIME=0 \
 *        -s ALLOW_MEMORY_GROWTH=0 \
 *        --no-entry \
 *        -s EXPORTED_RUNTIME_METHODS='["callMain"]' \
 *        -s MODULARIZE=0
 *
 *   This produces index.js + index.wasm — drop both alongside
 *   index.html and serve with any static HTTP server.
 * ============================================================
 */
