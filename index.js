/**
 * index.js  —  Library Book Tracking + Wishlist + Genre Suggestion System
 * Mirrors MAIN.c logic exactly (structs, functions, switch/case, file I/O)
 *
 * Usage (Node.js):
 *   node index.js
 *
 * This file is SELF-CONTAINED. No index.wasm required.
 * All program logic from MAIN.c is implemented here in JavaScript.
 */

'use strict';
const readline = require('readline');

// ============================================================
//  CONSTANTS  (mirrors #define in MAIN.c)
// ============================================================
const MAX_BOOKS       = 100;
const MAX_WISHLIST    = 50;
const MAX_GENRE_BOOKS = 4;
const MAX_GENRES      = 8;
const FILE_NAME       = 'books.txt';
const WISH_FILE       = 'wishlist.txt';
const fs = require('fs');

// ============================================================
//  GENRE DATABASE  (mirrors GENRE_BOOKS[8][4] in MAIN.c)
// ============================================================
const GENRE_NAMES = [
  'Fiction','Science','History','Mystery',
  'Poetry','Philosophy','Technology','Drama'
];

const GENRE_BOOKS = [
  [ // Fiction
    {title:'One Hundred Years of Solitude',author:'Garcia Marquez',desc:'Multigenerational saga — magical realism at its finest.',rating:'5/5'},
    {title:'The Name of the Rose',         author:'Umberto Eco',   desc:'A monk investigates mysterious deaths in a medieval abbey.',rating:'4/5'},
    {title:'Beloved',                      author:'Toni Morrison', desc:"Haunting tale of slavery's aftermath and memory.",rating:'5/5'},
    {title:"Midnight's Children",          author:'Salman Rushdie',desc:"Born at India's independence, Saleem's life mirrors his nation.",rating:'4.5/5'},
  ],
  [ // Science
    {title:'A Brief History of Time',            author:'Stephen Hawking',desc:'Universe origins explained for general readers.',rating:'5/5'},
    {title:'The Selfish Gene',                   author:'Richard Dawkins',desc:'Evolution reframed through the lens of the gene.',rating:'4.5/5'},
    {title:'Sapiens',                            author:'Yuval Harari',   desc:'Humankind from the Stone Age to the present.',rating:'5/5'},
    {title:'The Structure of Sci. Revolutions',  author:'Thomas Kuhn',    desc:'Science progresses through paradigm shifts.',rating:'4/5'},
  ],
  [ // History
    {title:'The Guns of August',   author:'Barbara Tuchman',desc:'Opening weeks of WWI — masterful narrative history.',rating:'5/5'},
    {title:'Annihilation of Caste',author:'B.R. Ambedkar',  desc:'Searing critique of caste discrimination in India.',rating:'5/5'},
    {title:'The Silk Roads',       author:'Peter Frankopan',desc:'Bold retelling of world history centred on the East.',rating:'4.5/5'},
    {title:'Churchill: A Life',    author:'Martin Gilbert', desc:"Definitive biography of the 20th century's icon.",rating:'4/5'},
  ],
  [ // Mystery
    {title:'And Then There Were None',   author:'Agatha Christie',  desc:'Ten strangers on an island die one by one.',rating:'5/5'},
    {title:'The Big Sleep',              author:'Raymond Chandler', desc:'Marlowe navigates the seedy underworld of LA.',rating:'4.5/5'},
    {title:'In the Woods',               author:'Tana French',      desc:'Murder linked to a decades-old disappearance in Ireland.',rating:'4/5'},
    {title:'The Girl with Dragon Tattoo',author:'Stieg Larsson',    desc:'Journalist and hacker investigate a 40-year-old case.',rating:'4/5'},
  ],
  [ // Poetry
    {title:'Gitanjali',       author:'Rabindranath Tagore',desc:'Song offerings — Nobel Prize-winning lyrical prose.',rating:'5/5'},
    {title:'Leaves of Grass', author:'Walt Whitman',       desc:'Revolutionary collection celebrating democracy and nature.',rating:'5/5'},
    {title:'Selected Poems',  author:'Pablo Neruda',       desc:"Passionate odes and elegies from Chile's greatest poet.",rating:'4.5/5'},
    {title:'Ariel',           author:'Sylvia Plath',       desc:'Intensely personal poems from the final months of her life.',rating:'5/5'},
  ],
  [ // Philosophy
    {title:'Meditations',           author:'Marcus Aurelius', desc:'Private notes of a Roman emperor — stoic timeless manual.',rating:'5/5'},
    {title:'Thus Spoke Zarathustra',author:'Nietzsche',       desc:'The Uebermensch and will to power.',rating:'4.5/5'},
    {title:'Being and Nothingness', author:'Jean-Paul Sartre',desc:'Founding text of existentialist philosophy.',rating:'4/5'},
    {title:'The Republic',          author:'Plato',           desc:'Socratic dialogues on justice and the ideal state.',rating:'5/5'},
  ],
  [ // Technology
    {title:'The Pragmatic Programmer',author:'Hunt & Thomas',     desc:'Classic guide to software craftsmanship.',rating:'5/5'},
    {title:'Clean Code',              author:'Robert C. Martin',  desc:'Principles for writing clean, maintainable software.',rating:'4.5/5'},
    {title:'Goedel, Escher, Bach',    author:'Douglas Hofstadter',desc:'Pulitzer-winning exploration of consciousness and math.',rating:'5/5'},
    {title:'The Innovators',          author:'Walter Isaacson',   desc:'How hackers and geeks created the digital revolution.',rating:'4/5'},
  ],
  [ // Drama
    {title:'Hamlet',              author:'Shakespeare',   desc:'The prince of Denmark wrestles with duty and revenge.',rating:'5/5'},
    {title:'A Raisin in the Sun', author:'L. Hansberry',  desc:'A Black Chicago family confronts prejudice and dreams.',rating:'5/5'},
    {title:'Death of a Salesman', author:'Arthur Miller', desc:'Tragedy of Willy Loman, destroyed by the American Dream.',rating:'5/5'},
    {title:'Waiting for Godot',   author:'Samuel Beckett',desc:'Two men wait endlessly — absurdism defined.',rating:'4.5/5'},
  ],
];

// ============================================================
//  GLOBAL DATA  (mirrors global arrays in MAIN.c)
// ============================================================
let books      = [];   // struct Book
let wishlist   = [];   // struct WishEntry
let totalBooks = 0;
let totalWish  = 0;
let nextWishID = 1;

// ============================================================
//  FILE I/O  (mirrors loadBooksFromFile / saveBooksToFile)
// ============================================================
function loadBooksFromFile() {
  try {
    const lines = fs.readFileSync(FILE_NAME, 'utf8').trim().split('\n');
    for (const line of lines) {
      if (!line || totalBooks >= MAX_BOOKS) break;
      const parts = line.split(',');
      if (parts.length >= 6) {
        books.push({
          bookID:   parts[0],
          title:    parts[1],
          author:   parts[2],
          genre:    parts[3],
          isIssued: parts[4] === '1',
          issuedTo: parts[5] || '',
        });
        totalBooks++;
      }
    }
    console.log(`[Info] Loaded ${totalBooks} book record(s).`);
  } catch (e) { /* first run — no file yet */ }
}

function saveBooksToFile() {
  const lines = books.map(b =>
    `${b.bookID},${b.title},${b.author},${b.genre},${b.isIssued?1:0},${b.issuedTo}`
  );
  try { fs.writeFileSync(FILE_NAME, lines.join('\n')); }
  catch (e) { console.log('[Error] Could not save books file.'); }
}

function loadWishlistFromFile() {
  try {
    const lines = fs.readFileSync(WISH_FILE, 'utf8').trim().split('\n');
    for (const line of lines) {
      if (!line || totalWish >= MAX_WISHLIST) break;
      const parts = line.split(',');
      if (parts.length >= 4) {
        const id = parseInt(parts[0]);
        wishlist.push({ wishID: id, title: parts[1], author: parts[2], genre: parts[3] });
        if (id >= nextWishID) nextWishID = id + 1;
        totalWish++;
      }
    }
    console.log(`[Info] Loaded ${totalWish} wishlist entry/entries.`);
  } catch (e) { /* first run */ }
}

function saveWishlistToFile() {
  const lines = wishlist.map(w => `${w.wishID},${w.title},${w.author},${w.genre}`);
  try { fs.writeFileSync(WISH_FILE, lines.join('\n')); }
  catch (e) { console.log('[Error] Could not save wishlist file.'); }
}

// ============================================================
//  HELPERS  (mirrors isValidName, readLine, readInt)
// ============================================================
function isValidName(s) {
  if (!s || s.trim() === '') return false;
  return !/\d/.test(s);
}

function printBookRow(b, showIssuedTo = false) {
  console.log(`  ID     : ${b.bookID}`);
  console.log(`  Title  : ${b.title}`);
  console.log(`  Author : ${b.author}`);
  console.log(`  Genre  : ${b.genre}`);
  console.log(`  Status : ${b.isIssued ? 'On Loan' : 'Available'}`);
  if (showIssuedTo && b.isIssued) console.log(`  Issued to : ${b.issuedTo}`);
  console.log('  ---------------');
}

// ============================================================
//  MAIN LOOP  (mirrors main() + do-while in MAIN.c)
// ============================================================
async function main() {
  loadBooksFromFile();
  loadWishlistFromFile();

  console.log('\n========================================');
  console.log('   LIBRARY BOOK TRACKING SYSTEM');
  console.log('   + Wishlist  +  Genre Suggestions');
  console.log('========================================');

  const rl = readline.createInterface({ input: process.stdin, output: process.stdout });
  const ask = (q) => new Promise(res => rl.question(q, res));

  let running = true;
  while (running) {
    showMenu();
    const choice = parseInt(await ask('Enter choice: '));

    switch (choice) {
      case 1: await addBook(ask);         break;
      case 2: await issueBook(ask);       break;
      case 3: await returnBook(ask);      break;
      case 4: await searchBook(ask);      break;
      case 5: viewIssuedBooks();          break;
      case 6: viewAllBooks();             break;
      case 7: await manageWishlist(ask);  break;
      case 8: await genreSuggestions(ask);break;
      case 0: console.log('\nGoodbye! Happy reading.\n'); running = false; break;
      default: console.log('[Error] Invalid choice. Enter 0–8.');
    }
  }
  rl.close();
}

// ============================================================
//  showMenu  (mirrors showMenu() in MAIN.c)
// ============================================================
function showMenu() {
  console.log('\n--- MAIN MENU ---');
  console.log('1. Add New Book');
  console.log('2. Issue Book to Student');
  console.log('3. Return Book');
  console.log('4. Search Book (ID or Title)');
  console.log('5. View Issued Books');
  console.log('6. View All Books');
  console.log(`7. Reading Wishlist  [${totalWish} saved]`);
  console.log('8. Book Suggestions by Genre');
  console.log('0. Exit');
}

// ============================================================
//  addBook  (mirrors addBook() in MAIN.c)
// ============================================================
async function addBook(ask) {
  if (totalBooks >= MAX_BOOKS) { console.log(`[Error] Collection is full (${MAX_BOOKS} books).`); return; }

  const id = (await ask('Enter Book ID (e.g. B001): ')).trim().toUpperCase();
  if (!id) { console.log('[Error] Book ID cannot be empty.'); return; }
  if (books.find(b => b.bookID === id)) { console.log(`[Error] Book ID "${id}" already exists.`); return; }

  const title = (await ask('Enter Title: ')).trim();
  if (!title) { console.log('[Error] Title cannot be empty.'); return; }

  const author = (await ask('Enter Author: ')).trim();
  if (!isValidName(author)) { console.log('[Error] Author name invalid (empty or contains digits).'); return; }

  const genreIn = (await ask('Enter Genre (Fiction, Science, History …): ')).trim();
  const genre = genreIn || 'General';

  const bk = { bookID: id, title, author, genre, isIssued: false, issuedTo: '' };
  books.push(bk); totalBooks++;
  saveBooksToFile();

  console.log('\n=== BOOK ADDED ===');
  printBookRow(bk);
}

// ============================================================
//  issueBook  (mirrors issueBook() in MAIN.c)
// ============================================================
async function issueBook(ask) {
  const id = (await ask('Enter Book ID to issue: ')).trim().toUpperCase();
  const bk = books.find(b => b.bookID === id);
  if (!bk) { console.log(`[Error] No book with ID "${id}".`); return; }
  if (bk.isIssued) { console.log(`[Error] "${bk.title}" is already on loan to ${bk.issuedTo}.`); return; }

  const reg = (await ask('Enter Student Register Number: ')).trim().toUpperCase();
  if (!reg) { console.log('[Error] Register number cannot be empty.'); return; }

  bk.isIssued = true; bk.issuedTo = reg;
  saveBooksToFile();
  console.log(`[Success] "${bk.title}" issued to student ${reg}.`);
}

// ============================================================
//  returnBook  (mirrors returnBook() in MAIN.c)
// ============================================================
async function returnBook(ask) {
  const id = (await ask('Enter Book ID to return: ')).trim().toUpperCase();
  const bk = books.find(b => b.bookID === id);
  if (!bk) { console.log(`[Error] No book with ID "${id}".`); return; }
  if (!bk.isIssued) { console.log(`[Error] "${bk.title}" is not currently on loan.`); return; }

  const prev = bk.issuedTo; bk.isIssued = false; bk.issuedTo = '';
  saveBooksToFile();
  console.log(`[Success] "${bk.title}" returned by student ${prev}. Now available.`);
}

// ============================================================
//  searchBook  (mirrors searchBook() in MAIN.c)
// ============================================================
async function searchBook(ask) {
  console.log('Search by: 1) Book ID   2) Title keyword');
  const choice = parseInt(await ask('Choice: '));

  if (choice === 1) {
    const id = (await ask('Enter Book ID: ')).trim().toUpperCase();
    const bk = books.find(b => b.bookID === id);
    if (!bk) console.log(`[Error] No book with ID "${id}".`);
    else { console.log('\n--- BOOK FOUND ---'); printBookRow(bk, true); }
  } else if (choice === 2) {
    const kw = (await ask('Enter title keyword: ')).trim().toLowerCase();
    const res = books.filter(b => b.title.toLowerCase().includes(kw));
    if (!res.length) console.log(`[Error] No books matching "${kw}".`);
    else { console.log(`\n--- ${res.length} RESULT(S) ---`); res.forEach(b => printBookRow(b)); }
  } else {
    console.log('[Error] Enter 1 or 2.');
  }
}

// ============================================================
//  viewIssuedBooks / viewAllBooks
// ============================================================
function viewIssuedBooks() {
  console.log('\n--- CURRENTLY ISSUED BOOKS ---');
  const iss = books.filter(b => b.isIssued);
  if (!iss.length) { console.log('[Info] No books are currently on loan.'); return; }
  iss.forEach(b => printBookRow(b, true));
  console.log(`[Info] Total on loan: ${iss.length}`);
}

function viewAllBooks() {
  console.log(`\n--- ALL BOOKS (${totalBooks}) ---`);
  if (!totalBooks) { console.log('[Info] Catalogue is empty. Add books using Option 1.'); return; }
  books.forEach(b => printBookRow(b));
}

// ============================================================
//  manageWishlist  ★ NEW — mirrors manageWishlist() in MAIN.c
// ============================================================
async function manageWishlist(ask) {
  console.log(`\n--- READING WISHLIST (${totalWish} / ${MAX_WISHLIST}) ---`);
  console.log('1. View all wishlist entries');
  console.log('2. Add a book manually to wishlist');
  console.log('3. Remove a book from wishlist');
  console.log('0. Back to main menu');
  const choice = parseInt(await ask('Choice: '));

  if (choice === 0) return;

  // ── VIEW ──────────────────────────────────────────────────
  if (choice === 1) {
    if (!totalWish) {
      console.log('[Info] Your wishlist is empty.');
      console.log('       Use Genre Suggestions (Option 8) to discover titles!');
      return;
    }
    console.log(`\n  ${'#ID'.padEnd(5)} ${'Title'.padEnd(36)} ${'Author'.padEnd(26)} Genre`);
    console.log(`  ${'---'.padEnd(5)} ${'-----'.padEnd(36)} ${'------'.padEnd(26)} -----`);
    wishlist.forEach(w =>
      console.log(`  #${String(w.wishID).padEnd(4)} ${w.title.substring(0,35).padEnd(36)} ${w.author.substring(0,25).padEnd(26)} ${w.genre}`)
    );
    console.log(`\n[Info] ${totalWish} book(s) in wishlist.`);
    return;
  }

  // ── ADD MANUALLY ─────────────────────────────────────────
  if (choice === 2) {
    if (totalWish >= MAX_WISHLIST) { console.log(`[Error] Wishlist is full (${MAX_WISHLIST} entries).`); return; }

    const title = (await ask('Enter Book Title: ')).trim();
    if (!title) { console.log('[Error] Title cannot be empty.'); return; }
    if (wishlist.find(w => w.title.toLowerCase() === title.toLowerCase())) {
      console.log(`[Info] "${title}" is already in your wishlist.`); return;
    }
    const author = (await ask('Enter Author: ')).trim() || 'Unknown';
    const genre  = (await ask('Enter Genre: ')).trim()  || 'General';

    const w = { wishID: nextWishID++, title, author, genre };
    wishlist.push(w); totalWish++;
    saveWishlistToFile();
    console.log(`[Success] "${title}" added to wishlist! (#${w.wishID})`);
    return;
  }

  // ── REMOVE ───────────────────────────────────────────────
  if (choice === 3) {
    if (!totalWish) { console.log('[Info] Wishlist is already empty.'); return; }
    wishlist.forEach(w => console.log(`  #${String(w.wishID).padEnd(3)}  ${w.title}  —  ${w.author}`));
    const id = parseInt(await ask('Enter Wishlist ID # to remove: '));
    const idx = wishlist.findIndex(w => w.wishID === id);
    if (idx === -1) { console.log(`[Error] No wishlist entry with ID #${id}.`); return; }
    const removed = wishlist.splice(idx, 1)[0];
    totalWish--;
    saveWishlistToFile();
    console.log(`[Success] "${removed.title}" removed from wishlist.`);
    return;
  }

  console.log('[Error] Invalid choice.');
}

// ============================================================
//  genreSuggestions  ★ NEW — mirrors genreSuggestions() in MAIN.c
// ============================================================
async function genreSuggestions(ask) {
  console.log('\n--- BOOK SUGGESTIONS BY GENRE ---');
  GENRE_NAMES.forEach((g, i) => console.log(`  ${i + 1}. ${g}`));
  console.log('  0. Back');

  const choice = parseInt(await ask(`Select genre (1-${MAX_GENRES}): `));
  if (choice === 0) return;
  if (choice < 1 || choice > MAX_GENRES) { console.log(`[Error] Enter 1-${MAX_GENRES}.`); return; }

  const g = choice - 1;
  console.log(`\n=== ${GENRE_NAMES[g]} Recommendations ===`);
  GENRE_BOOKS[g].forEach((b, i) => {
    console.log(`\n  ${i + 1}. "${b.title}"`);
    console.log(`     Author : ${b.author}`);
    console.log(`     About  : ${b.desc}`);
    console.log(`     Rating : ${b.rating}`);
  });

  const pick = parseInt(await ask(`\nAdd one to wishlist? (1-${MAX_GENRE_BOOKS}, or 0 to skip): `));
  if (!pick || pick < 1 || pick > MAX_GENRE_BOOKS) return;
  if (totalWish >= MAX_WISHLIST) { console.log('[Error] Wishlist is full.'); return; }

  const chosen = GENRE_BOOKS[g][pick - 1];
  if (wishlist.find(w => w.title.toLowerCase() === chosen.title.toLowerCase())) {
    console.log(`[Info] "${chosen.title}" is already in your wishlist.`); return;
  }

  const w = { wishID: nextWishID++, title: chosen.title, author: chosen.author, genre: GENRE_NAMES[g] };
  wishlist.push(w); totalWish++;
  saveWishlistToFile();
  console.log(`[Success] "${chosen.title}" added to wishlist! (Wishlist ID #${w.wishID})`);
}

// ============================================================
//  Entry point
// ============================================================
main().catch(err => { console.error('[Fatal]', err); process.exit(1); });
