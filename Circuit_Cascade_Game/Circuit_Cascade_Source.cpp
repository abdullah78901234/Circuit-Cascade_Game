#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <iomanip>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <windows.h>
using namespace std;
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
	{ true,  true,  true,  true  },   // CROSS
	{ true,  true,  true,  true  },   // SOURCE
	{ true,  true,  true,  true  }    // BATTERY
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
const int LEVELS = 4;
const char LEVEL_NAME[LEVELS][20] = { "First Spark", "Twin Cells", "Power Grid", "Overload" };
const int LEVEL_MOVES[LEVELS] = { 25, 22, 20, 18 };
const int LEVEL_TARGET[LEVELS] = { 400, 1000, 1800, 2600 };
const int LEVEL_HINTS[LEVELS] = { 3, 3, 2, 2 };
// '?' = random tile, 'S' = source, 'B' = battery
const char LEVEL_LAYOUT[LEVELS][ROWS][COLS + 1] = {
	{ "????????", "????????", "????????", "S??????B", "????????", "????????", "????????", "????????" },
	{ "???????B", "????????", "????????", "????????", "S???????", "????????", "????????", "???????B" },
	{ "B??????B", "????????", "????????", "???S????", "????????", "????????", "????????", "???B????" },
	{ "B??????B", "????????", "????????", "???S????", "????????", "????????", "????????", "B??????B" }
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

// ---------- Added for Phase 3 (constants only) ----------
const int RESULT_NONE = 0;             // level still running
const int RESULT_WIN = 1;
const int RESULT_LOSS = 2;
const int RESULT_QUIT = 3;
const char HS_FILE[] = "highscores.txt";
const char MAIN_MENU_TEXT[] = "MAIN MENU\n 1  Play a level\n 2  How to play\n 3  High score\n 0  Exit\n";
const char BANNER_TEXT[] = "==============================================================\n"
"   \033[93mC I R C U I T   C A S C A D E\033[0m\n"
"   Connect the source to the batteries. Trigger cascades.\n"
"   Developed by \033[90mMUHAMMAD ABDULLAH & MINAHIL\033[0m.\n"
"==============================================================\n";
const char LEVEL_MENU_TEXT[] = "\nCHOOSE A LEVEL\n"
"  1  First Spark   moves 25   target  400   hints 3\n"
"  2  Twin Cells    moves 22   target 1000   hints 3\n"
"  3  Power Grid    moves 20   target 1800   hints 2\n"
"  4  Overload      moves 18   target 2600   hints 2\n"
"  0  Back\n";
void enableColors();
bool readLine(char line[]);
void trimSpaces(char text[]);
int splitTokens(const char line[], char tokens[][TOKEN_SIZE]);
void toUpperText(char text[]);
bool parseInt(const char text[], int& value);
bool isValidName(const char name[]);
bool readPlayerName(char name[]);
int readMenuChoice(int low, int high, const char menu[], const char prompt[], const char error[]);
int parseDirection(const char token[]);
bool isInside(int r, int c);
bool opensToward(int type, int rot, int dir);
bool isConnected(const int type[][COLS], const int rot[][COLS], int r, int c, int dir);
void randomTile(int& type, int& rot);
void copyBoard(const int fromType[][COLS], const int fromRot[][COLS], int toType[][COLS], int toRot[][COLS]);
void startLevel(int level, int type[][COLS], int rot[][COLS]);
int findNetwork(const int type[][COLS], const int rot[][COLS], bool powered[][COLS], int& batteries);
bool checkRotate(const int type[][COLS], int r, int c, char message[]);
bool checkSwap(const int type[][COLS], const int rot[][COLS], int r, int c, int dir, char message[]);
void doRotate(int rot[][COLS], int r, int c);
void doSwap(int type[][COLS], int rot[][COLS], int r, int c, int dir);
int resolveCascades(int type[][COLS], int rot[][COLS], int& score, int& bestStage);
bool findHint(const int type[][COLS], const int rot[][COLS], char message[]);
void displayBoard(const int type[][COLS], const int rot[][COLS], const bool powered[][COLS]);
void displayScreen(int level, const char name[], int moves_left, int score, int scoretarget, int hintleft,
	const int type[][COLS], const int rot[][COLS], const bool powered[][COLS], const char message[]);
void showHelp();
void showHowToPlay();
bool addHighScore(char hs_names[][NAME_SIZE], int hs_scores[], int hs_levels[], int& hs_count, const char name[], int score, int level);
void showHighScores(const char hs_names[][NAME_SIZE], const int hs_scores[], const int hs_levels[], int hs_count);
bool loadHighScores(char hs_names[][NAME_SIZE], int hs_scores[], int hs_levels[], int& hs_count);
void saveHighScores(const char hs_names[][NAME_SIZE], const int hs_scores[], const int hs_levels[], int hs_count);
int playLevel(int level, const char name[], int& finalScore);
// Starts the game, loads the saved scores and runs the main menu until the player exits.
int main()
{
	char name[LINE_SIZE];
	char hs_names[MAX_SCORES][NAME_SIZE];
	int hs_scores[MAX_SCORES];
	int hs_levels[MAX_SCORES];
	int hs_count = 0;
	int choice;
	int l_choice;
	int finalScore = 0;
	enableColors();
	srand(static_cast<unsigned int>(time(0)));
	cout << BANNER_TEXT;
	if (!loadHighScores(hs_names, hs_scores, hs_levels, hs_count))
		cout << "Warning: highscores.txt is damaged. Starting with an empty high-score table." << endl;
	if (!readPlayerName(name))
		return 0;
	cout << "Welcome, " << name << "!" << endl << endl;
	do
	{
		choice = readMenuChoice(0, 3, MAIN_MENU_TEXT, "Enter choice: ", "\nEnter choice again: ");
		if (choice == 1)
		{
			cout << LEVEL_MENU_TEXT;
			l_choice = readMenuChoice(0, LEVELS, "", "Enter Choice: ", "  Please choose a number from 0 to 4.\n");
			if (l_choice == 0)
				cout << endl;
			else if (playLevel(l_choice, name, finalScore) == RESULT_WIN
				&& addHighScore(hs_names, hs_scores, hs_levels, hs_count, name, finalScore, l_choice))
				saveHighScores(hs_names, hs_scores, hs_levels, hs_count);
		}
		else if (choice == 2)
			showHowToPlay();
		else if (choice == 3)
			showHighScores(hs_names, hs_scores, hs_levels, hs_count);
	} while (choice != 0);
	return 0;
}
// Switches on colour support in the Windows console.
void enableColors()
{
	HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD dwMode = 0;
	GetConsoleMode(hOut, &dwMode);
	dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
	SetConsoleMode(hOut, dwMode);
}

// Reads one line of input; gives false when there is no more input.
bool readLine(char line[])
{
	cin.getline(line, LINE_SIZE);
	if (cin.eof() && cin.fail())
		return false;
	if (cin.fail())
	{
		cin.clear();
		cin.ignore(10000, '\n');
	}
	return true;
}

// Cuts off the extra spaces at the start and end of a text.
void trimSpaces(char text[])
{
	int len = static_cast<int>(strlen(text));
	int start = 0;
	int end = len - 1;
	while (start <= end && text[start] == ' ')
		start++;
	while (end >= start && text[end] == ' ')
		end--;
	int j = 0;
	for (int i = start; i <= end; i++)
	{
		text[j] = text[i];
		j++;
	}
	text[j] = '\0';
}

// Breaks a line into separate upper-case words and returns how many there are.
int splitTokens(const char line[], char tokens[][TOKEN_SIZE])
{
	int token_count = 0;
	int idx = 0;
	int line_len = static_cast<int>(strlen(line));
	while (idx < line_len && token_count < MAX_TOKENS)
	{
		while (idx < line_len && line[idx] == ' ')
			idx++;
		if (idx >= line_len)
			break;
		int t_len = 0;
		while (idx < line_len && line[idx] != ' ' && t_len < TOKEN_SIZE - 1)
		{
			tokens[token_count][t_len] = line[idx];
			t_len++;
			idx++;
		}
		tokens[token_count][t_len] = '\0';
		toUpperText(tokens[token_count]);
		token_count++;
	}
	return token_count;
}

// Turns every small letter in a text into a capital letter.
void toUpperText(char text[])
{
	for (int i = 0; text[i] != '\0'; i++)
	{
		if (text[i] >= 'a' && text[i] <= 'z')
			text[i] = static_cast<char>(text[i] - 32);
	}
}

// Turns a text of digits into a number; false if the text is not only digits.
bool parseInt(const char text[], int& outValue)
{
	int len = static_cast<int>(strlen(text));
	if (len < 1 || len > 9)
	{
		return false;
	}
	bool valid = true;
	int result = 0;
	for (int i = 0; i < len; i++)
	{
		if (text[i] < '0' || text[i] > '9')
		{
			valid = false;
			break;
		}
		result = result * 10 + (text[i] - '0');
	}
	if (!valid)
	{
		return false;
	}
	outValue = result;
	return true;
}
// Checks a name: 1 to 20 characters, only letters, digits and spaces, with at least one letter.
bool isValidName(const char name[])
{
	int len = static_cast<int>(strlen(name));
	if (len < 1 || len > 20)
		return false;
	bool hasLetter = false;
	for (int i = 0; i < len; i++)
	{
		char ch = name[i];
		bool upper = (ch >= 'A' && ch <= 'Z');
		bool lower = (ch >= 'a' && ch <= 'z');
		bool digit = (ch >= '0' && ch <= '9');
		if (upper || lower)
			hasLetter = true;
		if (!upper && !lower && !digit && ch != ' ')
			return false;
	}
	return hasLetter;
}

// Keeps asking until the player types a valid name.
bool readPlayerName(char name[])
{
	cout << "Enter your name: ";
	while (true)
	{
		if (!readLine(name))
			return false;
		trimSpaces(name);
		if (isValidName(name))
			return true;
		cout << "Enter the name again: ";
	}
}

// Shows a menu and keeps asking until the player enters a number in the allowed range.
int readMenuChoice(int low, int high, const char menu[], const char prompt[], const char error[])
{
	char rawLine[LINE_SIZE];
	int value = 0;
	while (true)
	{
		cout << menu << prompt;
		if (!readLine(rawLine))
			return low;
		trimSpaces(rawLine);
		if (parseInt(rawLine, value) && value >= low && value <= high)
			return value;
		cout << error;
	}
}

// Changes a direction word like U, UP or LEFT into its direction number, or -1 if it is wrong.
int parseDirection(const char token[])
{
	if (strcmp(token, "U") == 0 || strcmp(token, "UP") == 0)
		return UP;
	if (strcmp(token, "R") == 0 || strcmp(token, "RIGHT") == 0)
		return RIGHT;
	if (strcmp(token, "D") == 0 || strcmp(token, "DOWN") == 0)
		return DOWN;
	if (strcmp(token, "L") == 0 || strcmp(token, "LEFT") == 0)
		return LEFT;
	return -1;
}

// Tells whether a row and column are on the board.
bool isInside(int r, int c)
{
	return r >= 0 && r < ROWS && c >= 0 && c < COLS;
}

// Tells whether a tile has an open arm toward a direction after its rotation.
bool opensToward(int type, int rot, int dir)
{
	return BASE_OPEN[type][(dir - rot + 4) % 4];
}

// Tells whether a tile is joined to its neighbour in a direction (both sides open).
bool isConnected(const int type[][COLS], const int rot[][COLS], int r, int c, int dir)
{
	if (!opensToward(type[r][c], rot[r][c], dir))
		return false;
	int nr = r + ROW_STEP[dir];
	int nc = c + COL_STEP[dir];
	if (!isInside(nr, nc))
		return false;
	return opensToward(type[nr][nc], rot[nr][nc], (dir + 2) % 4);
}

// Picks a random wire tile type and a random rotation.
void randomTile(int& type, int& rot)
{
	int pick = rand() % 100;
	if (pick < GEN_WEIGHT[0])
		type = STRAIGHT;
	else if (pick < GEN_WEIGHT[0] + GEN_WEIGHT[1])
		type = CORNER;
	else if (pick < GEN_WEIGHT[0] + GEN_WEIGHT[1] + GEN_WEIGHT[2])
		type = TEE;
	else
		type = CROSS;
	rot = rand() % 4;
}

// Copies one board into another board.
void copyBoard(const int fromType[][COLS], const int fromRot[][COLS], int toType[][COLS], int toRot[][COLS])
{
	for (int r = 0; r < ROWS; r++)
	{
		for (int c = 0; c < COLS; c++)
		{
			toType[r][c] = fromType[r][c];
			toRot[r][c] = fromRot[r][c];
		}
	}
}

// Builds the board for a level, and for random boards makes sure there is no circuit at the start.
void startLevel(int level, int type[][COLS], int rot[][COLS])
{
	int idx = level - 1;
	bool devTest = (DEV_TEST >= 1 && DEV_TEST <= 4);
	int testIdx = 0;
	if (devTest)
		testIdx = DEV_TEST - 1;
	bool powered[ROWS][COLS];
	int batteries = 0;
	int attempts = 0;
	bool board_ready = false;
	while (!board_ready)
	{
		attempts++;
		for (int i = 0; i < ROWS; i++)
		{
			for (int j = 0; j < COLS; j++)
			{
				if (devTest)
				{
					char tileCh = TEST_BOARD[testIdx][i][j * 2];
					char rotCh = TEST_BOARD[testIdx][i][j * 2 + 1];
					if (tileCh == 'S')
						type[i][j] = SOURCE;
					else if (tileCh == 'B')
						type[i][j] = BATTERY;
					else if (tileCh == 'I')
						type[i][j] = STRAIGHT;
					else if (tileCh == 'L')
						type[i][j] = CORNER;
					else if (tileCh == 'T')
						type[i][j] = TEE;
					else
						type[i][j] = CROSS;
					if (type[i][j] == SOURCE || type[i][j] == BATTERY)
						rot[i][j] = 0;
					else
						rot[i][j] = rotCh - '0';
				}
				else if (LEVEL_LAYOUT[idx][i][j] == 'S')
				{
					type[i][j] = SOURCE;
					rot[i][j] = 0;
				}
				else if (LEVEL_LAYOUT[idx][i][j] == 'B')
				{
					type[i][j] = BATTERY;
					rot[i][j] = 0;
				}
				else
					randomTile(type[i][j], rot[i][j]);
			}
		}
		findNetwork(type, rot, powered, batteries);
		if (devTest || batteries == 0 || attempts >= START_TRIES)
			board_ready = true;
	}
}

// Finds every tile that gets power from the source and counts the powered wires and batteries.
int findNetwork(const int type[][COLS], const int rot[][COLS], bool powered[][COLS], int& batteries)
{
	int qRow[CELLS];
	int qCol[CELLS];
	int front = 0;
	int back = 0;
	int wires = 0;
	batteries = 0;
	for (int r = 0; r < ROWS; r++)
	{
		for (int c = 0; c < COLS; c++)
		{
			powered[r][c] = false;
			if (type[r][c] == SOURCE)
			{
				powered[r][c] = true;
				qRow[back] = r;
				qCol[back] = c;
				back++;
			}
		}
	}
	while (front < back)
	{
		int cr = qRow[front];
		int cc = qCol[front];
		front++;
		for (int d = 0; d < DIRS; d++)
		{
			int nr = cr + ROW_STEP[d];
			int nc = cc + COL_STEP[d];
			if (!isConnected(type, rot, cr, cc, d) || powered[nr][nc])
				continue;
			powered[nr][nc] = true;
			qRow[back] = nr;
			qCol[back] = nc;
			back++;
			if (type[nr][nc] == BATTERY)
				batteries++;
			else
				wires++;
		}
	}
	return wires;
}

// Checks if a tile can be rotated; if not, writes the reason in the message.
bool checkRotate(const int type[][COLS], int r, int c, char message[])
{
	if (!isInside(r, c))
	{
		strcpy(message, "\033[90mRow and column must be 1 to 8.\033[0m");
		return false;
	}
	if (type[r][c] == SOURCE || type[r][c] == BATTERY)
	{
		strcpy(message, "\033[90mThat tile is fixed and cannot be rotated.\033[0m");
		return false;
	}
	if (type[r][c] == CROSS)
	{
		strcpy(message, "\033[90mA cross looks the same in every direction.\033[0m");
		return false;
	}
	return true;
}

// Checks if two neighbouring tiles can be swapped; if not, writes the reason in the message.
bool checkSwap(const int type[][COLS], const int rot[][COLS], int r, int c, int dir, char message[])
{
	int nr = r + ROW_STEP[dir];
	int nc = c + COL_STEP[dir];
	if (!isInside(r, c) || !isInside(nr, nc))
	{
		strcpy(message, "\033[90mBoth tiles must be on the board.\033[0m");
		return false;
	}
	if (type[r][c] == SOURCE || type[r][c] == BATTERY || type[nr][nc] == SOURCE || type[nr][nc] == BATTERY)
	{
		strcpy(message, "\033[90mFixed tiles (S and B) cannot be swapped.\033[0m");
		return false;
	}
	bool identical = true;
	for (int d = 0; d < DIRS; d++)
	{
		if (opensToward(type[r][c], rot[r][c], d) != opensToward(type[nr][nc], rot[nr][nc], d))
			identical = false;
	}
	if (identical)
	{
		strcpy(message, "\033[90mThe two tiles are identical.\033[0m");
		return false;
	}
	return true;
}

// Turns a tile a quarter turn clockwise.
void doRotate(int rot[][COLS], int r, int c)
{
	rot[r][c] = (rot[r][c] + 1) % 4;
}

// Swaps a tile with its neighbour.
void doSwap(int type[][COLS], int rot[][COLS], int r, int c, int dir)
{
	int nr = r + ROW_STEP[dir];
	int nc = c + COL_STEP[dir];
	int tmp_type = type[r][c];
	int tmp_rot = rot[r][c];
	type[r][c] = type[nr][nc];
	rot[r][c] = rot[nr][nc];
	type[nr][nc] = tmp_type;
	rot[nr][nc] = tmp_rot;
}

// Scores each circuit stage, replaces the powered wires and repeats until no battery is powered.
int resolveCascades(int type[][COLS], int rot[][COLS], int& score, int& bestStage)
{
	bool powered[ROWS][COLS];
	int stage = 0;
	while (stage < MAX_STAGES)
	{
		int poweredBatteries = 0;
		int poweredWires = findNetwork(type, rot, powered, poweredBatteries);
		if (poweredBatteries <= 0)
			break;
		stage++;
		int mult = (stage < MAX_MULTIPLIER) ? stage : MAX_MULTIPLIER;
		int stage_points = poweredWires * POINTS_PER_TILE * mult + poweredBatteries * POINTS_BATTERY;
		score += stage_points;
		if (stage_points > bestStage)
			bestStage = stage_points;
		cout << "\033[92m" << (stage == 1 ? "CIRCUIT! Stage " : "CASCADE! Stage ") << stage << ": "
			<< poweredWires << " tiles x " << POINTS_PER_TILE << " x" << mult << " + " << poweredBatteries
			<< " battery x " << POINTS_BATTERY << " = " << stage_points << " points\033[0m" << endl;
		for (int r = 0; r < ROWS; r++)
		{
			for (int c = 0; c < COLS; c++)
			{
				if (powered[r][c] && type[r][c] != SOURCE && type[r][c] != BATTERY)
					randomTile(type[r][c], rot[r][c]);
			}
		}
	}
	return stage;
}

// Tries every possible move on a copy of the board and writes the best one as a hint.
bool findHint(const int type[][COLS], const int rot[][COLS], char message[])
{
	int simType[ROWS][COLS];
	int simRot[ROWS][COLS];
	bool simPowered[ROWS][COLS];
	char unused[LINE_SIZE];
	int best_score = -1;
	int best_mode = 0;
	int best_r = 0;
	int best_c = 0;
	int best_dir = 0;
	copyBoard(type, rot, simType, simRot);
	for (int mode = 1; mode <= 2; mode++)
	{
		for (int r = 0; r < ROWS; r++)
		{
			for (int c = 0; c < COLS; c++)
			{
				for (int d = 0; d < (mode == 1 ? 1 : DIRS); d++)
				{
					bool legal = (mode == 1) ? checkRotate(simType, r, c, unused) : checkSwap(simType, simRot, r, c, d, unused);
					if (!legal)
						continue;
					int old_rot = simRot[r][c];
					if (mode == 1)
						doRotate(simRot, r, c);
					else
						doSwap(simType, simRot, r, c, d);
					int sim_batteries = 0;
					int sim_wires = findNetwork(simType, simRot, simPowered, sim_batteries);
					int sim_val = sim_batteries * 1000 + sim_wires * 10;
					if (mode == 1)
						simRot[r][c] = old_rot;
					else
						doSwap(simType, simRot, r, c, d);
					if (sim_val > best_score)
					{
						best_score = sim_val;
						best_mode = mode;
						best_r = r;
						best_c = c;
						best_dir = d;
					}
				}
			}
		}
	}
	char rstr[] = { static_cast<char>('1' + best_r), '\0' };
	char cstr[] = { static_cast<char>('1' + best_c), '\0' };
	char dstr[] = { DIR_LETTER[best_dir], '\0' };
	if (best_mode == 0)
		strcpy(message, "\033[90mHint: try rotating or swapping a tile along a path toward B.\033[0m");
	else
	{
		strcpy(message, best_mode == 1 ? "\033[90mHint: try R " : "\033[90mHint: try S ");
		strcat(message, rstr);
		strcat(message, " ");
		strcat(message, cstr);
		if (best_mode == 2)
		{
			strcat(message, " ");
			strcat(message, dstr);
		}
		strcat(message, "\033[0m");
	}
	return best_mode != 0;
}

// Draws the board, using colours for powered and connected tiles.
void displayBoard(const int type[][COLS], const int rot[][COLS], const bool powered[][COLS])
{
	cout << endl << "        \033[96m1    2    3    4    5    6    7    8\033[0m" << endl;
	for (int i = 0; i < ROWS; i++)
	{
		cout << "      ";
		for (int j = 0; j < COLS; j++)
		{
			bool up = opensToward(type[i][j], rot[i][j], UP);
			if (up)
			{
				if (isConnected(type, rot, i, j, UP))
				{
					if (powered[i][j])
					{
						cout << "\033[93m";
					}
					else
					{
						cout << "\033[97m";
					}
				}
				else
				{
					if (powered[i][j])
					{
						cout << "\033[91m";
					}
					else
					{
						cout << "\033[90m";
					}
				}
				cout << "  |  ";
				cout << "\033[0m";
			}
			else
			{
				cout << "     ";
			}
		}
		cout << endl;
		cout << "   \033[96m" << (i + 1) << "\033[0m  ";
		for (int j = 0; j < COLS; j++)
		{
			bool left = opensToward(type[i][j], rot[i][j], LEFT);
			bool right = opensToward(type[i][j], rot[i][j], RIGHT);
			char center = '+';
			if (type[i][j] == SOURCE)
			{
				center = 'S';
			}
			else if (type[i][j] == BATTERY)
			{
				center = 'B';
			}
			else if (powered[i][j])
			{
				center = '*';
			}
			else if (type[i][j] == STRAIGHT)
			{
				if (rot[i][j] % 2 == 0)
				{
					center = '|';
				}
				else
				{
					center = '-';
				}
			}

			if (left)
			{
				if (isConnected(type, rot, i, j, LEFT))
				{
					if (powered[i][j])
					{
						cout << "\033[93m";
					}
					else
					{
						cout << "\033[97m";
					}
				}
				else
				{
					if (powered[i][j])
					{
						cout << "\033[91m";
					}
					else
					{
						cout << "\033[90m";
					}
				}
				cout << "--";
				cout << "\033[0m";
			}
			else
			{
				cout << "  ";
			}
			if (type[i][j] == SOURCE)
			{
				cout << "\033[95m";
			}
			else if (type[i][j] == BATTERY)
			{
				if (powered[i][j])
				{
					cout << "\033[92m";
				}
				else
				{
					cout << "\033[94m";
				}
			}
			else if (powered[i][j])
			{
				cout << "\033[93m";
			}
			else
			{
				cout << "\033[97m";
			}
			cout << center << "\033[0m";
			if (right)
			{
				if (isConnected(type, rot, i, j, RIGHT))
				{
					if (powered[i][j])
					{
						cout << "\033[93m";
					}
					else
					{
						cout << "\033[97m";
					}
				}
				else
				{
					if (powered[i][j])
					{
						cout << "\033[91m";
					}
					else
					{
						cout << "\033[90m";
					}
				}
				cout << "--";
				cout << "\033[0m";
			}
			else
			{
				cout << "  ";
			}
		}
		cout << "  \033[96m" << (i + 1) << "\033[0m" << endl;
		cout << "      ";
		for (int j = 0; j < COLS; j++)
		{
			bool down = opensToward(type[i][j], rot[i][j], DOWN);
			if (down)
			{
				if (isConnected(type, rot, i, j, DOWN))
				{
					if (powered[i][j])
					{
						cout << "\033[93m";
					}
					else
					{
						cout << "\033[97m";
					}
				}
				else
				{
					if (powered[i][j])
					{
						cout << "\033[91m";
					}
					else
					{
						cout << "\033[90m";
					}
				}
				cout << "  |  ";
				cout << "\033[0m";
			}
			else
			{
				cout << "     ";
			}
		}
		cout << endl;
	}
	cout << endl << "        \033[96m1    2    3    4    5    6    7    8\033[0m" << endl;
}

// Draws the whole level screen: heading, board, last message and the prompt.
void displayScreen(int level, const char name[], int moves_left, int score, int scoretarget, int hintleft,
	const int type[][COLS], const int rot[][COLS], const bool powered[][COLS], const char message[])
{
	int idx = level - 1;
	cout << setw(62) << setfill('=') << "" << endl;
	cout << setfill(' ');
	cout << " \033[1mLEVEL " << level << ": " << LEVEL_NAME[idx] << "\033[0m        Player: " << name << endl;
	cout << "Moves left: \033[90m" << moves_left << "/" << LEVEL_MOVES[idx] << "\033[0m    Score: \033[93m"
		<< score << " / " << scoretarget << "\033[0m    Hints: " << hintleft << endl;
	cout << setw(62) << setfill('=') << "" << endl;
	cout << setfill(' ');
	displayBoard(type, rot, powered);
	cout << " " << message << endl;
	cout << " Commands: R row col | S row col U/D/L/R | H = hint | HELP | Q = quit" << endl;
	cout << ">";
}

// Prints the list of commands and what the symbols mean.
void showHelp()
{
	cout << endl << "COMMANDS (capital or small letters both work)" << endl;
	cout << "  R row col          Rotate a tile a quarter turn clockwise.   Example: R 4 2" << endl;
	cout << "  S row col dir      Swap a tile with its neighbour U, D, L or R. Example: S 4 2 R" << endl;
	cout << "  H                  Hint: suggests a good move (limited, does not use a move)" << endl;
	cout << "  HELP               Show this list" << endl;
	cout << "  Q                  Quit the level (asks to confirm)" << endl << endl;
	cout << "SYMBOLS" << endl << "  S = source (energy starts here)     B = battery (connect it to score)" << endl;
	cout << "  | and - = straight wire   + = corner, T-junction or cross   * = powered wire" << endl;
	cout << "  Yellow = powered.  White = connected, no power.  Red arm = powered but leads nowhere." << endl;
	cout << "  Two tiles connect only when BOTH have an arm on the side they share." << endl;
}

// Prints the game rules followed by the help text.
void showHowToPlay()
{
	cout << "HOW TO PLAY" << endl;
	cout << "The board is an 8 x 8 grid of wire tiles. Energy leaves the source S and\nflows along wires.Two tiles connect only when both have an arm on the shared side.\nRotate or swap tiles to build a path from S to a battery B." << endl;
	cout << endl << "When a battery is powered you complete a CIRCUIT:" << endl;
	cout << "  - every powered wire tile is removed and replaced by a new random tile;" << endl;
	cout << "  - points = tiles x 10 x stage multiplier + 100 for each powered battery;" << endl;
	cout << "  - if the new tiles form another circuit, it is a CASCADE: the next stage scores again with a bigger\n   multiplier (x2, then x3 at most), up to 10 stages." << endl;
	cout << endl << "Each rotate or swap uses one move. Hints and help are free." << endl;
	cout << "Reach the target score before your moves run out to win the level." << endl;
	cout << "Moves you have left give a bonus of 10 points each." << endl;
	showHelp();
	cout << endl;
}

// Puts a score in its place in the top 5 table; false if the score is too low.
bool addHighScore(char hs_names[][NAME_SIZE], int hs_scores[], int hs_levels[], int& hs_count, const char name[], int score, int level)
{
	int pos = hs_count;
	for (int i = 0; i < hs_count; i++)
	{
		if (score > hs_scores[i])
		{
			pos = i;
			break;
		}
	}
	if (pos >= MAX_SCORES)
		return false;
	int limit = hs_count;
	if (limit >= MAX_SCORES)
		limit = MAX_SCORES - 1;
	for (int i = limit; i > pos; i--)
	{
		hs_scores[i] = hs_scores[i - 1];
		hs_levels[i] = hs_levels[i - 1];
		strcpy(hs_names[i], hs_names[i - 1]);
	}
	hs_scores[pos] = score;
	hs_levels[pos] = level;
	strncpy(hs_names[pos], name, NAME_SIZE - 1);
	hs_names[pos][NAME_SIZE - 1] = '\0';
	if (hs_count < MAX_SCORES)
		hs_count++;
	return true;
}

// Prints the high score table.
void showHighScores(const char hs_names[][NAME_SIZE], const int hs_scores[], const int hs_levels[], int hs_count)
{
	cout << endl << "HIGH SCORES" << endl;
	if (hs_count == 0)
		cout << "  No high scores recorded yet." << endl;
	for (int i = 0; i < hs_count; i++)
	{
		cout << "  " << (i + 1) << ". " << hs_names[i]
			<< " - " << hs_scores[i] << " pts (Level " << hs_levels[i] << ")" << endl;
	}
	cout << endl;
}

// Reads the scores from the file; false if the file is damaged.
bool loadHighScores(char hs_names[][NAME_SIZE], int hs_scores[], int hs_levels[], int& hs_count)
{
	hs_count = 0;
	ifstream in(HS_FILE);
	if (!in)
		return true;
	char tmpNames[MAX_SCORES][NAME_SIZE];
	int tmpScores[MAX_SCORES];
	int tmpLevels[MAX_SCORES];
	int n = 0;
	in >> n;
	if (in.fail() || n < 0 || n > MAX_SCORES)
		return false;
	in.ignore(1000, '\n');
	for (int i = 0; i < n; i++)
	{
		in.getline(tmpNames[i], NAME_SIZE);
		int len = static_cast<int>(strlen(tmpNames[i]));
		if (!in.fail() && len > 0 && tmpNames[i][len - 1] == '\r')
			tmpNames[i][len - 1] = '\0';
		if (in.fail() || !isValidName(tmpNames[i]))
			return false;
		in >> tmpScores[i] >> tmpLevels[i];
		if (in.fail() || tmpScores[i] < 0 || tmpLevels[i] < 1 || tmpLevels[i] > LEVELS)
			return false;
		in.ignore(1000, '\n');
	}
	for (int i = 0; i < n; i++)
		addHighScore(hs_names, hs_scores, hs_levels, hs_count, tmpNames[i], tmpScores[i], tmpLevels[i]);
	return true;
}

// Writes the high score table to the file.
void saveHighScores(const char hs_names[][NAME_SIZE], const int hs_scores[], const int hs_levels[], int hs_count)
{
	ofstream out(HS_FILE);
	if (!out)
		return;
	out << hs_count << "\n";
	for (int i = 0; i < hs_count; i++)
		out << hs_names[i] << "\n" << hs_scores[i] << " " << hs_levels[i] << "\n";
}

// Runs one level: reads the commands, handles moves, hints and quit, and checks for a win or loss.
int playLevel(int level, const char name[], int& finalScore)
{
	int idx = level - 1;
	int type[ROWS][COLS];
	int rot[ROWS][COLS];
	bool powered[ROWS][COLS];
	char rawLine[LINE_SIZE];
	char tokens[MAX_TOKENS][TOKEN_SIZE];
	char lastMessage[LINE_SIZE] = "OK. Build a path from S to a battery B.";
	int moves_left = LEVEL_MOVES[idx];
	int scoretarget = LEVEL_TARGET[idx];
	int hintleft = LEVEL_HINTS[idx];
	int used_moves = 0;
	int score = 0;
	int best_points = 0;
	int cascadesCount = 0;
	int batteries = 0;
	int result = RESULT_NONE;
	startLevel(level, type, rot);
	while (result == RESULT_NONE)
	{
		findNetwork(type, rot, powered, batteries);
		displayScreen(level, name, moves_left, score, scoretarget, hintleft, type, rot, powered, lastMessage);
		if (!readLine(rawLine))
		{
			result = RESULT_QUIT;
			continue;
		}
		int token_count = splitTokens(rawLine, tokens);
		bool accepted = false;
		int r = 0;
		int c = 0;
		if (token_count == 0)
			strcpy(lastMessage, "\033[90mType a command. HELP shows the list.\033[0m");
		else if (strcmp(tokens[0], "HELP") == 0)
		{
			showHelp();
			strcpy(lastMessage, "OK. Showing commands and symbols.");
		}
		else if (strcmp(tokens[0], "Q") == 0 || strcmp(tokens[0], "QUIT") == 0)
		{
			cout << "\033[90mQuit this level? Your score will not be saved. (Y/N):\033[0m ";
			bool sure = !readLine(rawLine);
			trimSpaces(rawLine);
			toUpperText(rawLine);
			if (sure || strcmp(rawLine, "Y") == 0 || strcmp(rawLine, "YES") == 0)
				result = RESULT_QUIT;
			else
				strcpy(lastMessage, "\033[90mOK. Back to the game.\033[0m");
		}
		else if (strcmp(tokens[0], "H") == 0 || strcmp(tokens[0], "HINT") == 0)
		{
			if (hintleft <= 0)
				strcpy(lastMessage, "\033[90mNo hints left in this level.\033[0m");
			else
			{
				findHint(type, rot, lastMessage);
				hintleft--;
			}
		}
		else if (strcmp(tokens[0], "R") == 0 || strcmp(tokens[0], "ROTATE") == 0)
		{
			if (token_count != 3 || !parseInt(tokens[1], r) || !parseInt(tokens[2], c))
				strcpy(lastMessage, "\033[90mUsage: R row col   (example: R 4 2)\033[0m");
			else if (checkRotate(type, r - 1, c - 1, lastMessage))
			{
				doRotate(rot, r - 1, c - 1);
				accepted = true;
				strcpy(lastMessage, "\033[90mOK. Rotated the tile at row ");
				strcat(lastMessage, tokens[1]);
				strcat(lastMessage, ", column ");
				strcat(lastMessage, tokens[2]);
				strcat(lastMessage, ".\033[0m");
			}
		}
		else if (strcmp(tokens[0], "S") == 0 || strcmp(tokens[0], "SWAP") == 0)
		{
			int dir = -1;
			if (token_count == 4 && parseInt(tokens[1], r) && parseInt(tokens[2], c))
				dir = parseDirection(tokens[3]);
			if (dir < 0)
				strcpy(lastMessage, "\033[90mUsage: S row col U/D/L/R   (example: S 4 2 R)\033[0m");
			else if (checkSwap(type, rot, r - 1, c - 1, dir, lastMessage))
			{
				doSwap(type, rot, r - 1, c - 1, dir);
				accepted = true;
				strcpy(lastMessage, "\033[90mOK. Swapped row ");
				strcat(lastMessage, tokens[1]);
				strcat(lastMessage, ", column ");
				strcat(lastMessage, tokens[2]);
				strcat(lastMessage, " with its neighbour ");
				strcat(lastMessage, tokens[3]);
				strcat(lastMessage, ".\033[0m");
			}
		}
		else
			strcpy(lastMessage, "\033[90mUnknown command. Type HELP for the list.\033[0m");
		if (!accepted)
			continue;
		moves_left--;
		used_moves++;
		int stages = resolveCascades(type, rot, score, best_points);
		if (stages > 1)
			cascadesCount += stages - 1;
		if (score >= scoretarget)
		{
			int bonus = moves_left * BONUS_PER_MOVE;
			score += bonus;
			result = RESULT_WIN;
			cout << endl << " \033[93m*** LEVEL COMPLETE! ***\033[0m" << endl;
			cout << " \033[90mScore " << (score - bonus) << " + bonus " << bonus
				<< " (" << moves_left << " moves left x " << BONUS_PER_MOVE
				<< ") = " << score << endl;
			cout << " Moves used: " << used_moves << "   Best stage: " << best_points
				<< " points" << "   Cascades: " << cascadesCount << endl;
			cout << " Your score is in the high-score table!\033[0m" << endl;
		}
		else if (moves_left == 0)
		{
			result = RESULT_LOSS;
			cout << endl << " \033[91m*** OUT OF MOVES! ***\033[0m" << endl;
			cout << " \033[90mFinal score: " << score << "   Target: " << scoretarget << "\033[0m" << endl;
		}
	}
	finalScore = score;
	return result;
}