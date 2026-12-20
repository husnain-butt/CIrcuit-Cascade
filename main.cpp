#define _CRT_SECURE_NO_WARNINGS
/*
Circuit Cascade 

*/
#include <iostream>
#include <iomanip>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include<string>
using namespace std;

// ===== STARTER DATA (constants, tables) =====
// ============================================================================
//  CIRCUIT CASCADE  -  STARTER DATA (constants and tables only, no logic)
//  Paste this above main(). Do not change the values.
// ============================================================================

// ---------- Board ----------
const int ROWS = 8;
const int COLS = 8;
const int CELLS = ROWS * COLS;          // 64

										// ---------- Tile types ----------
const int STRAIGHT = 0;
const int CORNER = 1;
const int TEE = 2;                 // T-junction
const int CROSS = 3;
const int SOURCE = 4;                 // fixed
const int BATTERY = 5;                 // fixed
const int TILE_TYPES = 6;
const char TILE_CODE[TILE_TYPES] = { 'I', 'L', 'T', 'X', 'S', 'B' };

// ---------- Directions ----------
const int DIRS = 4;
const int UP = 0, RIGHT = 1, DOWN = 2, LEFT = 3;
const int ROW_STEP[DIRS] = { -1, 0, 1, 0 };
const int COL_STEP[DIRS] = { 0, 1, 0, -1 };
const char DIR_LETTER[DIRS] = { 'U', 'R', 'D', 'L' };

// Open sides of each tile at rotation 0, in the order UP, RIGHT, DOWN, LEFT.
// A tile with rotation rot is open toward dir when BASE_OPEN[type][(dir - rot + 4) % 4] is true.
const bool BASE_OPEN[TILE_TYPES][DIRS] = {
	{ true,  false, true,  false },   // STRAIGHT (rotation 0 = vertical)
	{ true,  true,  false, false },   // CORNER   (rotation 0 = up and right)
	{ true,  true,  true,  false },   // TEE      (rotation 0 = closed on the left)
	{ true,  true,  true,  true },   // CROSS
	{ true,  true,  true,  true },   // SOURCE
	{ true,  true,  true,  true }    // BATTERY
};

// ---------- Random tiles: chance out of 100 for STRAIGHT, CORNER, TEE, CROSS ----------
const int GEN_WEIGHT[4] = { 30, 35, 25, 10 };

// ---------- Rules ----------
const int MAX_STAGES = 10;         // at most 10 cascade stages after one move
const int MAX_MULTIPLIER = 3;          // stage multiplier: 1, 2, then 3 at most
const int POINTS_PER_TILE = 10;
const int POINTS_BATTERY = 100;
const int BONUS_PER_MOVE = 10;         // victory bonus for each move left
const int START_TRIES = 500;        // attempts to build a start board with no circuit

									// ---------- Levels ----------
const int LEVELS = 3;
const char LEVEL_NAME[LEVELS][20] = { "First Spark", "Twin Cells", "Power Grid" };
const int LEVEL_MOVES[LEVELS] = { 25, 22, 20 };
const int LEVEL_TARGET[LEVELS] = { 400, 1000, 1800 };
const int LEVEL_HINTS[LEVELS] = { 3, 3, 2 };
// '?' = random tile, 'S' = source, 'B' = battery
const char LEVEL_LAYOUT[LEVELS][ROWS][COLS + 1] = {
	{ "????????", "????????", "????????", "S??????B", "????????", "????????", "????????", "????????" },
	{ "???????B", "????????", "????????", "????????", "S???????", "????????", "????????", "???????B" },
	{ "B??????B", "????????", "????????", "???S????", "????????", "????????", "????????", "???B????" }
};

// ---------- High scores ----------
const int MAX_SCORES = 5;
const int NAME_SIZE = 21;              // 20 characters + '\0'

									   // ---------- Text input ----------
const int LINE_SIZE = 200;
const int MAX_TOKENS = 6;
const int TOKEN_SIZE = 20;

// ---------- Test boards (for testing only) ----------
// Set DEV_TEST to 1, 2, 3 or 4 to start every level with test board V1 to V4
// instead of random tiles. Set it back to 0 before you submit.
// Each cell is 2 characters: the tile code, then its rotation (0 to 3).
const int DEV_TEST = 0;
const char TEST_BOARD[4][ROWS][2 * COLS + 1] = {
	{ // V1
		"I0I2I2L1T0T1L3X2",
		"T3L2I0L3L3L1T1L1",
		"I1L1I2T1L3X2T2L3",
		"S0I1I1I0I1I1I1B0",
		"L1L1T2X3L2X3L1L2",
		"T0L0I0I0L1T0X1L1",
		"I0L0I2L1L0I0I0I0",
		"L2I1X1T0L0L1I0L0" },
		{ // V2
			"I0I2I2L1T0T1L3X2",
			"T3L2I0L3L3L1T1L1",
			"I1L1I2I1L3X2T2L3",
			"S0I1I1I0I1I1I1B0",
			"L1L1T2X3L2X3L1L2",
			"T0L0I0I0L1T0X1L1",
			"I0L0I2L1L0I0I0I0",
			"L2I1X1T0L0L1I0L0" },
			{ // V3
				"L3T3L3L3I1L3B0L1",
				"I3X3T1X3L1I2I0X3",
				"I3X3L0I1L3I1I0L3",
				"S0I1I1I0I1I1T2T3",
				"I3T1T3L0L1T2I0X1",
				"I1L0T3L2T0I1I0I0",
				"I1L2L1T0I2I3I0X1",
				"T1T1I0T3L2I0B0L1" },
				{ // V4
					"T0L3T0I3L2T1I3B0",
					"L2I3I2L3L2L1T2T2",
					"I3X1L3I0L1I2T2X1",
					"L3L3I2L1I3L0I3L0",
					"S0I1L1T1I0L1I2L3",
					"L1T2I0I2L2I1X1L2",
					"L3I1L3L2L0L3L1L3",
					"T1X2T3T3I1L3L1L2" }
};

int main() {
	system("cls");                         // lets the Windows console show colours
	srand((unsigned)time(0));           // seed the random numbers once

										// ===== VARIABLES: colours, player, high scores =====
	const char C_RESET[] = "\033[0m";
	const char C_BOLD[] = "\033[1;97m";
	const char C_YEL[] = "\033[1;93m";
	const char C_RED[] = "\033[1;91m";
	const char C_GREY[] = "\033[90m";
	const char C_WHITE[] = "\033[97m";
	const char C_CYAN[] = "\033[1;96m";
	const char C_GREEN[] = "\033[1;92m";
	const char C_MAG[] = "\033[1;95m";
	const char C_SBOX[] = "\033[1;97;45m";   // source: white on purple
	const char C_BOFF[] = "\033[1;30;46m";   // battery: dark on cyan
	const char C_BON[] = "\033[1;30;42m";   // powered battery: dark on green
	const char BAR[] = "==============================================================";

	char line[LINE_SIZE];
	char name[NAME_SIZE] = "";
	char hsName[MAX_SCORES][NAME_SIZE];
	int hsScore[MAX_SCORES];
	int hsLevel[MAX_SCORES];
	int hsCount = 0;

	// ===== NAME INPUT (D1) =====
	cout << C_GREY << BAR << C_RESET << "\n";
	cout << "   " << C_YEL << "C I R C U I T   C A S C A D E" << C_RESET << "\n";
	cout << "   Connect the source to the batteries. Trigger cascades.\n";
	cout << C_GREY << BAR << C_RESET << "\n";
	bool nameOk = false;
	while (!nameOk) {
		cout << "Enter your name: ";
		// DUPLICATE 1 of 5: read one line (D1)
		if (!cin.getline(line, LINE_SIZE)) {
			if (cin.eof()) return 0;        // input ended: finish quietly
			cin.clear();
			cin.ignore(10000, '\n');
			line[0] = '\0';
		}
		int first = 0;
		int last = (int)strlen(line);
		while (line[first] == ' ') first++;
		while (last > first && line[last - 1] == ' ') last--;
		int nameLen = last - first;
		bool valid = (nameLen >= 1 && nameLen <= 20);
		int letters = 0;
		for (int i = first; i < last; i++) {
			bool isLetter = (line[i] >= 'A' && line[i] <= 'Z') || (line[i] >= 'a' && line[i] <= 'z');
			bool isDigit = (line[i] >= '0' && line[i] <= '9');
			if (isLetter) letters++;
			else if (!isDigit && line[i] != ' ') valid = false;
		}
		if (valid && letters >= 1) {
			for (int i = 0; i < nameLen; i++) name[i] = line[first + i];
			name[nameLen] = '\0';
			nameOk = true;
			cout << "Welcome, " << name << "!\n";
		}
		else {
			cout << "Invalid name. Use 1 to 20 letters, digits or spaces, with at least one letter.\n";
		}
	}

	// ===== MAIN MENU LOOP (D1) =====
	while (true) {
		cout << "\nMAIN MENU\n";
		cout << "  1 Play a level\n  2 How to play\n  3 High scores\n  0 Exit\n";
		int choice = -1;
		while (choice < 0) {
			cout << "Choice: ";
			// DUPLICATE 2 of 5: read one line (D1)
			if (!cin.getline(line, LINE_SIZE)) {
				if (cin.eof()) return 0;        // input ended: finish quietly
				cin.clear();
				cin.ignore(10000, '\n');
				line[0] = '\0';
			}
			// DUPLICATE 1 of 4: split the line into words and make them upper case (D4)
			int tokenCountM = 0;
			bool wordTooLongM = false;
			char tokensM[MAX_TOKENS][TOKEN_SIZE];
			{
				int i = 0;
				while (line[i] != '\0') {
					while (line[i] == ' ') i++;
					if (line[i] == '\0') break;
					int wlen = 0;
					while (line[i] != '\0' && line[i] != ' ') {
						char ch = line[i];
						if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
						if (tokenCountM < MAX_TOKENS) {
							if (wlen < TOKEN_SIZE - 1) tokensM[tokenCountM][wlen] = ch;
							else wordTooLongM = true;
						}
						wlen++;
						i++;
					}
					if (tokenCountM < MAX_TOKENS) {
						int endAt = (wlen < TOKEN_SIZE - 1) ? wlen : TOKEN_SIZE - 1;
						tokensM[tokenCountM][endAt] = '\0';
					}
					tokenCountM++;
				}
			}
			bool allDigits = (tokenCountM == 1 && !wordTooLongM);
			int number = 0;
			if (allDigits) {
				for (int i = 0; tokensM[0][i] != '\0'; i++) {
					if (tokensM[0][i] < '0' || tokensM[0][i] > '9') allDigits = false;
					else if (number < 100000) number = number * 10 + (tokensM[0][i] - '0');
				}
			}
			if (!allDigits) cout << "Please type a number.\n";
			else if (number > 3) cout << "Please choose a number from 0 to 3.\n";
			else choice = number;
		}

		if (choice == 0) {
			cout << "Goodbye!\n";
			break;
		}

		// ===== HOW TO PLAY (D3) =====
		if (choice == 2) {
			cout << "\n" << C_YEL << "HOW TO PLAY" << C_RESET << "\n";
			cout << "  Energy starts at the source S and flows along wires. Rotate and swap tiles\n";
			cout << "  to build a path from S to a battery B.\n";
			cout << "  Two tiles connect only if BOTH have an arm on the side they share.\n";
			cout << "  When a battery is powered you complete a circuit: the powered wires are\n";
			cout << "  scored and replaced by new random tiles. If the new tiles make another\n";
			cout << "  circuit it is a cascade with a bigger multiplier (x1, x2, x3 at most).\n";
			cout << "  Stage points = powered wire tiles x 10 x multiplier + 100 per battery.\n";
			cout << "  Reach the target score before your moves run out. Each move left gives\n";
			cout << "  a bonus of 10 points when you win.\n";
			cout << "\n" << C_YEL << "COMMANDS" << C_RESET << "\n";
			cout << "  R row col          rotate a tile a quarter turn clockwise (1 move)\n";
			cout << "  S row col U/D/L/R  swap a tile with its neighbour (1 move)\n";
			cout << "  H                  hint (free, limited per level)\n";
			cout << "  HELP               show the commands and symbols (free)\n";
			cout << "  Q                  quit the level (asks Y/N)\n";
			continue;
		}

		// ===== HIGH SCORES (D7) =====
		if (choice == 3) {
			cout << "\n" << C_YEL << "HIGH SCORES" << C_RESET << "\n";
			if (hsCount == 0) {
				cout << "No levels completed yet.\n";
			}
			else {
				for (int i = 0; i < hsCount; i++) {
					cout << "  " << i + 1 << ". " << left << setw(21) << hsName[i]
						<< right << setw(6) << hsScore[i] << "   Level " << hsLevel[i] << "\n";
				}
			}
			continue;
		}

		// ===== LEVEL MENU (D1) =====
		cout << "\nCHOOSE A LEVEL\n";
		for (int i = 0; i < LEVELS; i++) {
			cout << "  " << i + 1 << " " << left << setw(12) << LEVEL_NAME[i] << right
				<< " moves " << setw(2) << LEVEL_MOVES[i] << "   target " << setw(4) << LEVEL_TARGET[i]
				<< "   hints " << LEVEL_HINTS[i] << "\n";
		}
		cout << "  0 Back\n";
		int level = -1;
		while (level < 0) {
			cout << "Choice: ";
			// DUPLICATE 3 of 5: read one line (D1)
			if (!cin.getline(line, LINE_SIZE)) {
				if (cin.eof()) return 0;        // input ended: finish quietly
				cin.clear();
				cin.ignore(10000, '\n');
				line[0] = '\0';
			}
			// DUPLICATE 2 of 4: split the line into words and make them upper case (D4)
			int tokenCountL = 0;
			bool wordTooLongL = false;
			char tokensL[MAX_TOKENS][TOKEN_SIZE];
			{
				int i = 0;
				while (line[i] != '\0') {
					while (line[i] == ' ') i++;
					if (line[i] == '\0') break;
					int wlen = 0;
					while (line[i] != '\0' && line[i] != ' ') {
						char ch = line[i];
						if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
						if (tokenCountL < MAX_TOKENS) {
							if (wlen < TOKEN_SIZE - 1) tokensL[tokenCountL][wlen] = ch;
							else wordTooLongL = true;
						}
						wlen++;
						i++;
					}
					if (tokenCountL < MAX_TOKENS) {
						int endAt = (wlen < TOKEN_SIZE - 1) ? wlen : TOKEN_SIZE - 1;
						tokensL[tokenCountL][endAt] = '\0';
					}
					tokenCountL++;
				}
			}
			bool allDigits = (tokenCountL == 1 && !wordTooLongL);
			int number = 0;
			if (allDigits) {
				for (int i = 0; tokensL[0][i] != '\0'; i++) {
					if (tokensL[0][i] < '0' || tokensL[0][i] > '9') allDigits = false;
					else if (number < 100000) number = number * 10 + (tokensL[0][i] - '0');
				}
			}
			if (!allDigits) cout << "Please type a number.\n";
			else if (number > 3) cout << "Please choose a number from 0 to 3.\n";
			else level = number;
		}
		if (level == 0) continue;       // back to the main menu

										// ===== PLAY A LEVEL =====
										// ----- start the level (D2) -----
		int type[ROWS][COLS];
		int rot[ROWS][COLS];
		bool powered[ROWS][COLS];
		int tiles = 0, batteries = 0;
		int movesLeft = LEVEL_MOVES[level - 1];
		int totalMoves = LEVEL_MOVES[level - 1];
		int target = LEVEL_TARGET[level - 1];
		int hints = LEVEL_HINTS[level - 1];
		int score = 0, bestStage = 0, movesUsed = 0, cascades = 0;
		int endState = 0;               // 0 playing, 1 won, 2 lost, 3 quit
		int scoreBefore = 0, bonus = 0;
		char msg[200];
		strcpy(msg, "OK. Build a path from S to a battery.");
		int testBoard = DEV_TEST;

		int tries = 0;
		do {
			for (int r = 0; r < ROWS; r++) {
				for (int c = 0; c < COLS; c++) {
					if (testBoard >= 1 && testBoard <= 4) {
						char code = TEST_BOARD[testBoard - 1][r][2 * c];
						rot[r][c] = TEST_BOARD[testBoard - 1][r][2 * c + 1] - '0';
						type[r][c] = STRAIGHT;
						for (int t = 0; t < TILE_TYPES; t++)
							if (TILE_CODE[t] == code) type[r][c] = t;
					}
					else if (LEVEL_LAYOUT[level - 1][r][c] == 'S') {
						type[r][c] = SOURCE;
						rot[r][c] = 0;
					}
					else if (LEVEL_LAYOUT[level - 1][r][c] == 'B') {
						type[r][c] = BATTERY;
						rot[r][c] = 0;
					}
					else {
						// DUPLICATE 1 of 2: random tile (D2)
						{
							int pick = rand() % 100;
							int newType;
							if (pick < GEN_WEIGHT[0]) newType = STRAIGHT;
							else if (pick < GEN_WEIGHT[0] + GEN_WEIGHT[1]) newType = CORNER;
							else if (pick < GEN_WEIGHT[0] + GEN_WEIGHT[1] + GEN_WEIGHT[2]) newType = TEE;
							else newType = CROSS;
							type[r][c] = newType;
							rot[r][c] = rand() % 4;
						}
					}
				}
			}
			// DUPLICATE 1 of 4: network search (D5), same as the other copies
			{
				int qR[CELLS], qC[CELLS];
				int qHead = 0, qTail = 0;
				for (int a = 0; a < ROWS; a++)
					for (int b = 0; b < COLS; b++)
						powered[a][b] = false;
				tiles = 0;
				batteries = 0;
				for (int a = 0; a < ROWS; a++) {
					for (int b = 0; b < COLS; b++) {
						if (type[a][b] == SOURCE) {
							powered[a][b] = true;           // mark BEFORE adding to the queue
							qR[qTail] = a;
							qC[qTail] = b;
							qTail++;
						}
					}
				}
				while (qHead < qTail) {
					int cr = qR[qHead];
					int cc = qC[qHead];
					qHead++;
					for (int d = 0; d < DIRS; d++) {
						int nr = cr + ROW_STEP[d];
						int nc = cc + COL_STEP[d];
						if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS && !powered[nr][nc]
							&& BASE_OPEN[type[cr][cc]][(d - rot[cr][cc] + 4) % 4]
							&& BASE_OPEN[type[nr][nc]][((d + 2) % 4 - rot[nr][nc] + 4) % 4]) {
							powered[nr][nc] = true;
							qR[qTail] = nr;
							qC[qTail] = nc;
							qTail++;
						}
					}
				}
				for (int a = 0; a < ROWS; a++) {
					for (int b = 0; b < COLS; b++) {
						if (powered[a][b]) {
							if (type[a][b] == BATTERY) batteries++;
							else if (type[a][b] != SOURCE) tiles++;
						}
					}
				}
			}
			tries++;
		} while (batteries > 0 && tries < START_TRIES && testBoard == 0);

		// ----- level loop -----
		while (true) {
			// ===== SHOW SCREEN (D3) =====
			cout << "\n" << C_GREY << BAR << C_RESET << "\n";
			cout << "  " << C_BOLD << "LEVEL " << level << ": " << LEVEL_NAME[level - 1] << C_RESET
				<< "        Player: " << name << "\n";
			cout << "  Moves left: " << C_BOLD << movesLeft << "/" << totalMoves << C_RESET
				<< "    Score: " << C_YEL << score << " / " << target << C_RESET
				<< "    Hints: " << hints << "\n";
			cout << C_GREY << BAR << C_RESET << "\n\n";
			cout << "     ";
			for (int c = 0; c < COLS; c++) cout << C_CYAN << "  " << c + 1 << "  " << C_RESET;
			cout << "\n";
			for (int r = 0; r < ROWS; r++) {
				for (int ln = 0; ln < 3; ln++) {
					if (ln == 1) cout << "  " << C_CYAN << r + 1 << C_RESET << "  ";
					else cout << "     ";
					for (int c = 0; c < COLS; c++) {
						int t = type[r][c];
						int rr = rot[r][c];
						for (int seg = 0; seg < 3; seg++) {
							int w = (seg == 1) ? 1 : 2;
							if (ln == 1 && seg == 1) {
								// centre symbol
								if (t == SOURCE) {
									cout << C_SBOX << 'S' << C_RESET;
								}
								else if (t == BATTERY) {
									if (powered[r][c]) cout << C_BON; else cout << C_BOFF;
									cout << 'B' << C_RESET;
								}
								else if (powered[r][c]) {
									cout << C_YEL << '*' << C_RESET;
								}
								else {
									cout << C_WHITE;
									if (t == STRAIGHT) cout << ((rr % 2 == 0) ? '|' : '-');
									else cout << '+';
									cout << C_RESET;
								}
							}
							else {
								// which side does this part of the cell show?
								int dd = -1;
								if (ln == 0 && seg == 1) dd = UP;
								else if (ln == 2 && seg == 1) dd = DOWN;
								else if (ln == 1 && seg == 0) dd = LEFT;
								else if (ln == 1 && seg == 2) dd = RIGHT;
								bool open = false;
								if (dd >= 0) open = BASE_OPEN[t][(dd - rr + 4) % 4];
								if (!open) {
									for (int k = 0; k < w; k++) cout << ' ';
								}
								else {
									int nr = r + ROW_STEP[dd];
									int nc = c + COL_STEP[dd];
									bool conn = (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS
										&& BASE_OPEN[type[nr][nc]][((dd + 2) % 4 - rot[nr][nc] + 4) % 4]);
									if (powered[r][c]) {
										if (conn) cout << C_YEL;
										else if (t < SOURCE) cout << C_RED;
										else cout << C_GREY;
									}
									else {
										if (conn) cout << C_WHITE; else cout << C_GREY;
									}
									char armChar = (dd == UP || dd == DOWN) ? '|' : '-';
									for (int k = 0; k < w; k++) cout << armChar;
									cout << C_RESET;
								}
							}
						}
					}
					if (ln == 1) cout << "  " << C_CYAN << r + 1 << C_RESET;
					cout << "\n";
				}
			}
			cout << "     ";
			for (int c = 0; c < COLS; c++) cout << C_CYAN << "  " << c + 1 << "  " << C_RESET;
			cout << "\n\n";
			if (strncmp(msg, "OK.", 3) != 0 && strncmp(msg, "Hint", 4) != 0 && strncmp(msg, "Command list", 12) != 0)
				cout << C_RED;
			else
				cout << C_BOLD;
			cout << msg << C_RESET << "\n";
			if (endState != 0) break;
			cout << C_GREY << "Commands: R row col | S row col U/D/L/R | H = hint | HELP | Q = quit" << C_RESET << "\n";

			// ===== READ AND CHECK A COMMAND (D4) =====
			cout << "> ";
			// DUPLICATE 4 of 5: read one line (D1)
			if (!cin.getline(line, LINE_SIZE)) {
				if (cin.eof()) return 0;        // input ended: finish quietly
				cin.clear();
				cin.ignore(10000, '\n');
				line[0] = '\0';
			}
			// DUPLICATE 3 of 4: split the line into words and make them upper case (D4)
			int tokenCountC = 0;
			bool wordTooLongC = false;
			char tokensC[MAX_TOKENS][TOKEN_SIZE];
			{
				int i = 0;
				while (line[i] != '\0') {
					while (line[i] == ' ') i++;
					if (line[i] == '\0') break;
					int wlen = 0;
					while (line[i] != '\0' && line[i] != ' ') {
						char ch = line[i];
						if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
						if (tokenCountC < MAX_TOKENS) {
							if (wlen < TOKEN_SIZE - 1) tokensC[tokenCountC][wlen] = ch;
							else wordTooLongC = true;
						}
						wlen++;
						i++;
					}
					if (tokenCountC < MAX_TOKENS) {
						int endAt = (wlen < TOKEN_SIZE - 1) ? wlen : TOKEN_SIZE - 1;
						tokensC[tokenCountC][endAt] = '\0';
					}
					tokenCountC++;
				}
			}
			if (tokenCountC == 0) {
				strcpy(msg, "Type a command. HELP shows the list.");
				continue;
			}
			if (wordTooLongC) {
				strcpy(msg, "Unknown command. Type HELP for the list.");
				continue;
			}
			// numbers in words 2 and 3 (used by R and S)
			bool numsOk = false;
			int num1 = 0, num2 = 0;
			if (tokenCountC >= 3) {
				numsOk = true;
				for (int w = 1; w <= 2; w++) {
					int val = 0;
					for (int i = 0; tokensC[w][i] != '\0'; i++) {
						if (tokensC[w][i] < '0' || tokensC[w][i] > '9') numsOk = false;
						else if (val < 100000) val = val * 10 + (tokensC[w][i] - '0');
					}
					if (w == 1) num1 = val; else num2 = val;
				}
			}
			bool accepted = false;

			if (strcmp(tokensC[0], "R") == 0 || strcmp(tokensC[0], "ROTATE") == 0) {
				// ----- rotate -----
				if (tokenCountC != 3 || !numsOk) {
					strcpy(msg, "Usage: R row col");
				}
				else if (num1 < 1 || num1 > ROWS || num2 < 1 || num2 > COLS) {
					strcpy(msg, "Row and column must be 1 to 8.");
				}
				else if (type[num1 - 1][num2 - 1] == SOURCE || type[num1 - 1][num2 - 1] == BATTERY) {
					strcpy(msg, "That tile is fixed and cannot be rotated.");
				}
				else if (type[num1 - 1][num2 - 1] == CROSS) {
					strcpy(msg, "A cross looks the same in every direction, so rotating it does nothing.");
				}
				else {
					rot[num1 - 1][num2 - 1] = (rot[num1 - 1][num2 - 1] + 1) % 4;
					accepted = true;
					char rowText[2] = { (char)('0' + num1), '\0' };
					char colText[2] = { (char)('0' + num2), '\0' };
					strcpy(msg, "OK. Rotated the tile at row ");
					strcat(msg, rowText);
					strcat(msg, ", column ");
					strcat(msg, colText);
					strcat(msg, ".");
				}
			}
			else if (strcmp(tokensC[0], "S") == 0 || strcmp(tokensC[0], "SWAP") == 0) {
				// ----- swap -----
				int dir = -1;
				if (tokenCountC == 4) {
					if (strcmp(tokensC[3], "U") == 0 || strcmp(tokensC[3], "UP") == 0) dir = UP;
					else if (strcmp(tokensC[3], "R") == 0 || strcmp(tokensC[3], "RIGHT") == 0) dir = RIGHT;
					else if (strcmp(tokensC[3], "D") == 0 || strcmp(tokensC[3], "DOWN") == 0) dir = DOWN;
					else if (strcmp(tokensC[3], "L") == 0 || strcmp(tokensC[3], "LEFT") == 0) dir = LEFT;
				}
				if (tokenCountC != 4 || !numsOk || dir < 0) {
					strcpy(msg, "Usage: S row col U/D/L/R");
				}
				else {
					int r1 = num1 - 1, c1 = num2 - 1;
					int r2 = r1 + ROW_STEP[dir], c2 = c1 + COL_STEP[dir];
					bool inside = (num1 >= 1 && num1 <= ROWS && num2 >= 1 && num2 <= COLS
						&& r2 >= 0 && r2 < ROWS && c2 >= 0 && c2 < COLS);
					if (!inside) {
						strcpy(msg, "Both tiles must be on the board.");
					}
					else if (type[r1][c1] == SOURCE || type[r1][c1] == BATTERY
						|| type[r2][c2] == SOURCE || type[r2][c2] == BATTERY) {
						strcpy(msg, "Fixed tiles (S and B) cannot be swapped.");
					}
					else {
						bool identical = true;
						for (int d = 0; d < DIRS; d++)
							if (BASE_OPEN[type[r1][c1]][(d - rot[r1][c1] + 4) % 4]
								!= BASE_OPEN[type[r2][c2]][(d - rot[r2][c2] + 4) % 4])
								identical = false;
						if (identical) {
							strcpy(msg, "The two tiles are identical, so swapping them changes nothing.");
						}
						else {
							int tmp = type[r1][c1]; type[r1][c1] = type[r2][c2]; type[r2][c2] = tmp;
							tmp = rot[r1][c1]; rot[r1][c1] = rot[r2][c2]; rot[r2][c2] = tmp;
							accepted = true;
							char rowText[2] = { (char)('0' + num1), '\0' };
							char colText[2] = { (char)('0' + num2), '\0' };
							strcpy(msg, "OK. Swapped the tile at row ");
							strcat(msg, rowText);
							strcat(msg, ", column ");
							strcat(msg, colText);
							strcat(msg, " with the tile ");
							if (dir == UP) strcat(msg, "above.");
							else if (dir == RIGHT) strcat(msg, "to the right.");
							else if (dir == DOWN) strcat(msg, "below.");
							else strcat(msg, "to the left.");
						}
					}
				}
			}
			else if (strcmp(tokensC[0], "H") == 0 || strcmp(tokensC[0], "HINT") == 0) {
				// ===== HINT (D7) =====
				if (hints == 0) {
					strcpy(msg, "No hints left in this level.");
				}
				else {
					hints--;
					int bestTiles = tiles;      // powered wire tiles on the real board now
					bool hintFound = false, hasBest = false;
					int foundR = 0, foundC = 0, foundK = 0;
					int bestR = 0, bestC = 0, bestK = 0;
					for (int r = 0; r < ROWS && !hintFound; r++) {
						for (int c = 0; c < COLS && !hintFound; c++) {
							for (int k = 0; k < 3 && !hintFound; k++) {
								// work on a COPY of the board, never on the real one
								int tType[ROWS][COLS];
								int tRot[ROWS][COLS];
								bool tPowered[ROWS][COLS];
								for (int a = 0; a < ROWS; a++) {
									for (int b = 0; b < COLS; b++) {
										tType[a][b] = type[a][b];
										tRot[a][b] = rot[a][b];
									}
								}
								bool legal = false;
								int r2 = r, c2 = c;
								if (k == 0) {
									legal = (tType[r][c] != SOURCE && tType[r][c] != BATTERY && tType[r][c] != CROSS);
								}
								else {
									if (k == 1) c2 = c + 1; else r2 = r + 1;
									if (r2 < ROWS && c2 < COLS
										&& tType[r][c] != SOURCE && tType[r][c] != BATTERY
										&& tType[r2][c2] != SOURCE && tType[r2][c2] != BATTERY) {
										legal = false;
										for (int d = 0; d < DIRS; d++)
											if (BASE_OPEN[tType[r][c]][(d - tRot[r][c] + 4) % 4]
												!= BASE_OPEN[tType[r2][c2]][(d - tRot[r2][c2] + 4) % 4])
												legal = true;       // different open sides: not identical
									}
								}
								if (legal) {
									if (k == 0) {
										tRot[r][c] = (tRot[r][c] + 1) % 4;
									}
									else {
										int tmp = tType[r][c]; tType[r][c] = tType[r2][c2]; tType[r2][c2] = tmp;
										tmp = tRot[r][c]; tRot[r][c] = tRot[r2][c2]; tRot[r2][c2] = tmp;
									}
									int tTiles = 0, tBatt = 0;
									// DUPLICATE 2 of 4: network search (D5), same as the other copies
									{
										int qR[CELLS], qC[CELLS];
										int qHead = 0, qTail = 0;
										for (int a = 0; a < ROWS; a++)
											for (int b = 0; b < COLS; b++)
												tPowered[a][b] = false;
										tTiles = 0;
										tBatt = 0;
										for (int a = 0; a < ROWS; a++) {
											for (int b = 0; b < COLS; b++) {
												if (tType[a][b] == SOURCE) {
													tPowered[a][b] = true;           // mark BEFORE adding to the queue
													qR[qTail] = a;
													qC[qTail] = b;
													qTail++;
												}
											}
										}
										while (qHead < qTail) {
											int cr = qR[qHead];
											int cc = qC[qHead];
											qHead++;
											for (int d = 0; d < DIRS; d++) {
												int nr = cr + ROW_STEP[d];
												int nc = cc + COL_STEP[d];
												if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS && !tPowered[nr][nc]
													&& BASE_OPEN[tType[cr][cc]][(d - tRot[cr][cc] + 4) % 4]
													&& BASE_OPEN[tType[nr][nc]][((d + 2) % 4 - tRot[nr][nc] + 4) % 4]) {
													tPowered[nr][nc] = true;
													qR[qTail] = nr;
													qC[qTail] = nc;
													qTail++;
												}
											}
										}
										for (int a = 0; a < ROWS; a++) {
											for (int b = 0; b < COLS; b++) {
												if (tPowered[a][b]) {
													if (tType[a][b] == BATTERY) tBatt++;
													else if (tType[a][b] != SOURCE) tTiles++;
												}
											}
										}
									}
									if (tBatt > 0) {
										hintFound = true;
										foundR = r; foundC = c; foundK = k;
									}
									else if (tTiles > bestTiles) {
										bestTiles = tTiles;
										hasBest = true;
										bestR = r; bestC = c; bestK = k;
									}
								}
							}
						}
					}
					if (hintFound || hasBest) {
						int hr = hintFound ? foundR : bestR;
						int hc = hintFound ? foundC : bestC;
						int hk = hintFound ? foundK : bestK;
						char move[12];
						move[0] = (hk == 0) ? 'R' : 'S';
						move[1] = ' ';
						move[2] = (char)('0' + hr + 1);
						move[3] = ' ';
						move[4] = (char)('0' + hc + 1);
						if (hk == 0) {
							move[5] = '\0';
						}
						else {
							move[5] = ' ';
							move[6] = (hk == 1) ? 'R' : 'D';
							move[7] = '\0';
						}
						strcpy(msg, "Hint: ");
						strcat(msg, move);
						if (hintFound) {
							strcat(msg, " completes a circuit.");
						}
						else {
							char count[4];
							if (bestTiles >= 10) {
								count[0] = (char)('0' + bestTiles / 10);
								count[1] = (char)('0' + bestTiles % 10);
								count[2] = '\0';
							}
							else {
								count[0] = (char)('0' + bestTiles);
								count[1] = '\0';
							}
							strcat(msg, " grows the powered network to ");
							strcat(msg, count);
							strcat(msg, " tiles.");
						}
					}
					else {
						strcpy(msg, "Hint: no single move helps. Try to build a path toward a battery.");
					}
				}
			}
			else if (strcmp(tokensC[0], "HELP") == 0) {
				// ----- help -----
				cout << "\n" << C_YEL << "COMMANDS" << C_RESET << "\n";
				cout << "  R row col          rotate a tile a quarter turn clockwise (1 move)\n";
				cout << "  S row col U/D/L/R  swap a tile with its neighbour (1 move)\n";
				cout << "  H                  hint (free, limited per level)\n";
				cout << "  HELP               show this list (free)\n";
				cout << "  Q                  quit the level (asks Y/N)\n";
				cout << C_YEL << "SYMBOLS" << C_RESET << "\n";
				cout << "  " << C_YEL << "* and yellow arms" << C_RESET << "  powered wire (energy flows)\n";
				cout << "  " << C_WHITE << "| - +" << C_RESET << "              wire that is not powered\n";
				cout << "  " << C_RED << "red arm" << C_RESET << "           powered wire whose open side leads nowhere\n";
				cout << "  " << C_GREY << "grey arm" << C_RESET << "          open side that does not connect\n";
				cout << "  S = source, B = battery (fixed, cannot be rotated or swapped)\n";
				strcpy(msg, "Command list shown above.");
			}
			else if (strcmp(tokensC[0], "Q") == 0 || strcmp(tokensC[0], "QUIT") == 0) {
				// ----- quit with confirmation -----
				cout << "Quit this level? Your score will not be saved. (Y/N): ";
				// DUPLICATE 5 of 5: read one line (D1)
				if (!cin.getline(line, LINE_SIZE)) {
					if (cin.eof()) return 0;        // input ended: finish quietly
					cin.clear();
					cin.ignore(10000, '\n');
					line[0] = '\0';
				}
				// DUPLICATE 4 of 4: split the line into words and make them upper case (D4)
				int tokenCountQ = 0;
				bool wordTooLongQ = false;
				char tokensQ[MAX_TOKENS][TOKEN_SIZE];
				{
					int i = 0;
					while (line[i] != '\0') {
						while (line[i] == ' ') i++;
						if (line[i] == '\0') break;
						int wlen = 0;
						while (line[i] != '\0' && line[i] != ' ') {
							char ch = line[i];
							if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
							if (tokenCountQ < MAX_TOKENS) {
								if (wlen < TOKEN_SIZE - 1) tokensQ[tokenCountQ][wlen] = ch;
								else wordTooLongQ = true;
							}
							wlen++;
							i++;
						}
						if (tokenCountQ < MAX_TOKENS) {
							int endAt = (wlen < TOKEN_SIZE - 1) ? wlen : TOKEN_SIZE - 1;
							tokensQ[tokenCountQ][endAt] = '\0';
						}
						tokenCountQ++;
					}
				}
				if (tokenCountQ == 1 && !wordTooLongQ
					&& (strcmp(tokensQ[0], "Y") == 0 || strcmp(tokensQ[0], "YES") == 0)) {
					endState = 3;
					break;
				}
				strcpy(msg, "OK. Back to the game.");
			}
			else {
				strcpy(msg, "Unknown command. Type HELP for the list.");
			}

			if (!accepted) continue;        // refused move or free command: no move used

											// ===== CIRCUITS, CASCADES, SCORING (D6) =====
			movesLeft--;
			movesUsed++;
			// DUPLICATE 3 of 4: network search (D5), same as the other copies
			{
				int qR[CELLS], qC[CELLS];
				int qHead = 0, qTail = 0;
				for (int a = 0; a < ROWS; a++)
					for (int b = 0; b < COLS; b++)
						powered[a][b] = false;
				tiles = 0;
				batteries = 0;
				for (int a = 0; a < ROWS; a++) {
					for (int b = 0; b < COLS; b++) {
						if (type[a][b] == SOURCE) {
							powered[a][b] = true;           // mark BEFORE adding to the queue
							qR[qTail] = a;
							qC[qTail] = b;
							qTail++;
						}
					}
				}
				while (qHead < qTail) {
					int cr = qR[qHead];
					int cc = qC[qHead];
					qHead++;
					for (int d = 0; d < DIRS; d++) {
						int nr = cr + ROW_STEP[d];
						int nc = cc + COL_STEP[d];
						if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS && !powered[nr][nc]
							&& BASE_OPEN[type[cr][cc]][(d - rot[cr][cc] + 4) % 4]
							&& BASE_OPEN[type[nr][nc]][((d + 2) % 4 - rot[nr][nc] + 4) % 4]) {
							powered[nr][nc] = true;
							qR[qTail] = nr;
							qC[qTail] = nc;
							qTail++;
						}
					}
				}
				for (int a = 0; a < ROWS; a++) {
					for (int b = 0; b < COLS; b++) {
						if (powered[a][b]) {
							if (type[a][b] == BATTERY) batteries++;
							else if (type[a][b] != SOURCE) tiles++;
						}
					}
				}
			}
			int stage = 0;
			while (batteries > 0 && stage < MAX_STAGES) {
				stage++;
				int multiplier = (stage < MAX_MULTIPLIER) ? stage : MAX_MULTIPLIER;
				int points = tiles * POINTS_PER_TILE * multiplier + batteries * POINTS_BATTERY;
				score += points;
				if (points > bestStage) bestStage = points;
				if (stage == 1) cout << C_GREEN << "CIRCUIT! Stage " << stage;
				else cout << C_MAG << "CASCADE! Stage " << stage;
				cout << ": " << tiles << " tiles x 10 x" << multiplier << " + " << batteries;
				if (batteries == 1) cout << " battery";
				else cout << " batteries";
				cout << " x 100 = " << points << " points" << C_RESET << "\n";
				for (int a = 0; a < ROWS; a++) {
					for (int b = 0; b < COLS; b++) {
						if (powered[a][b] && type[a][b] != SOURCE && type[a][b] != BATTERY) {
							// DUPLICATE 2 of 2: random tile (D2)
							{
								int pick = rand() % 100;
								int newType;
								if (pick < GEN_WEIGHT[0]) newType = STRAIGHT;
								else if (pick < GEN_WEIGHT[0] + GEN_WEIGHT[1]) newType = CORNER;
								else if (pick < GEN_WEIGHT[0] + GEN_WEIGHT[1] + GEN_WEIGHT[2]) newType = TEE;
								else newType = CROSS;
								type[a][b] = newType;
								rot[a][b] = rand() % 4;
							}
						}
					}
				}
				// DUPLICATE 4 of 4: network search (D5), same as the other copies
				{
					int qR[CELLS], qC[CELLS];
					int qHead = 0, qTail = 0;
					for (int a = 0; a < ROWS; a++)
						for (int b = 0; b < COLS; b++)
							powered[a][b] = false;
					tiles = 0;
					batteries = 0;
					for (int a = 0; a < ROWS; a++) {
						for (int b = 0; b < COLS; b++) {
							if (type[a][b] == SOURCE) {
								powered[a][b] = true;           // mark BEFORE adding to the queue
								qR[qTail] = a;
								qC[qTail] = b;
								qTail++;
							}
						}
					}
					while (qHead < qTail) {
						int cr = qR[qHead];
						int cc = qC[qHead];
						qHead++;
						for (int d = 0; d < DIRS; d++) {
							int nr = cr + ROW_STEP[d];
							int nc = cc + COL_STEP[d];
							if (nr >= 0 && nr < ROWS && nc >= 0 && nc < COLS && !powered[nr][nc]
								&& BASE_OPEN[type[cr][cc]][(d - rot[cr][cc] + 4) % 4]
								&& BASE_OPEN[type[nr][nc]][((d + 2) % 4 - rot[nr][nc] + 4) % 4]) {
								powered[nr][nc] = true;
								qR[qTail] = nr;
								qC[qTail] = nc;
								qTail++;
							}
						}
					}
					for (int a = 0; a < ROWS; a++) {
						for (int b = 0; b < COLS; b++) {
							if (powered[a][b]) {
								if (type[a][b] == BATTERY) batteries++;
								else if (type[a][b] != SOURCE) tiles++;
							}
						}
					}
				}
			}
			if (stage == 0) strcat(msg, " No circuit yet.");
			if (stage >= 2) cascades++;

			// ===== WIN CHECK FIRST, THEN LOSS CHECK (D6) =====
			if (score >= target) {
				scoreBefore = score;
				bonus = movesLeft * BONUS_PER_MOVE;
				score += bonus;
				endState = 1;
			}
			else if (movesLeft == 0) {
				endState = 2;
			}
		}

		// ===== END OF LEVEL SUMMARY =====
		if (endState == 1) {
			cout << "\n" << C_GREEN << "*** LEVEL COMPLETE! ***" << C_RESET << "\n";
			cout << "Score " << scoreBefore << " + bonus " << bonus << " (" << movesLeft
				<< " moves left x " << BONUS_PER_MOVE << ") = " << score << "\n";
			cout << "Moves used: " << movesUsed << "   Best stage: " << bestStage
				<< " points   Cascades: " << cascades << "\n";

			// ===== ADD TO HIGH SCORES (D7) =====
			int pos = hsCount;
			while (pos > 0 && hsScore[pos - 1] < score) pos--;     // equal scores stay ahead
			if (pos < MAX_SCORES) {
				int lastSlot = (hsCount < MAX_SCORES) ? hsCount : MAX_SCORES - 1;
				for (int i = lastSlot; i > pos; i--) {
					strcpy(hsName[i], hsName[i - 1]);
					hsScore[i] = hsScore[i - 1];
					hsLevel[i] = hsLevel[i - 1];
				}
				strcpy(hsName[pos], name);
				hsScore[pos] = score;
				hsLevel[pos] = level;
				if (hsCount < MAX_SCORES) hsCount++;
				cout << "Your score is in the high-score table!\n";
			}
			else {
				cout << "Your score was not high enough for the high-score table.\n";
			}
		}
		else if (endState == 2) {
			cout << "\n" << C_RED << "*** OUT OF MOVES ***" << C_RESET << "\n";
			cout << "Final score " << score << " / target " << target << ". Better luck next time!\n";
		}
		else {
			cout << "\nLevel ended. Back to the main menu.\n";
		}
	}

	system("pause");
}
