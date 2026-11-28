// PHM114 - Discrete Mathematics - Milestone 2
// Task 2: Digital Logic Circuit Simplification
//
// A circuit of logic gates drives a light bulb. The program prints the
// truth table of the original circuit and of the simplified circuit,
// checks that they are equivalent, and lists the inputs that turn the
// bulb ON. If a circuit is a tautology or unsatisfiable, the user can
// change one gate and test again.
//
// How to type a circuit expression (inputs are the letters A, B, C, D):
//   NOT  : ~A   or  !A   or  A'
//   AND  : A & B   or  A . B   or  A * B
//   OR   : A | B   or  A + B
//   XOR  : A ^ B
//   Gates as functions: AND(A,B)  OR(A,B,C)  NOT(A)  NAND(A,B)
//                       NOR(A,B)  XOR(A,B)   XNOR(A,B)
//   Constants 0 and 1, and brackets ( ) are allowed.
// Precedence (strongest first): NOT, AND, OR/XOR

#include <iostream>
#include <string>
using namespace std;

const int MAX_INPUTS = 4;    // 4 inputs -> 16 rows
const int MAX_ROWS = 16;
const int MAX_GATES = 15;
const int MAX_GATE_INPUTS = 10;

// ---------------- circuit inputs ----------------
char inputNames[MAX_INPUTS];
bool inputValues[MAX_INPUTS];
int inputCount = 0;
int rowCount = 0;

// ---------------- parser state ----------------
string formula;
int position = 0;
bool hasError = false;
string errorMessage;
int errorPosition = 0;

// ---------------- truth tables ----------------
string originalText;
string simplifiedText;
bool originalTable[MAX_ROWS];
string originalTitle = "original";   // becomes "changed" after a gate is changed
bool simplifiedTable[MAX_ROWS];

bool inputClosed = false;

// ======================================================================
//                         small helper functions
// ======================================================================

// Returns '1' for true and '0' for false.
char toBit(bool value)
{
    if (value)
        return '1';
    return '0';
}

// Checks if a character is a letter.
bool isLetter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

// Changes a small letter to a capital letter (other characters stay the same).
char toCapital(char c)
{
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 'A';
    return c;
}

// Changes a whole text to capital letters.
string toCapitalText(string text)
{
    string result = "";
    for (int i = 0; i < (int)text.length(); i++)
        result += toCapital(text[i]);
    return result;
}

// Removes spaces at the start and the end of a text.
string trimSpaces(string text)
{
    int start = 0;
    int end = (int)text.length() - 1;
    while (start <= end && text[start] == ' ')
        start++;
    while (end >= start && text[end] == ' ')
        end--;
    if (start > end)
        return "";
    return text.substr(start, end - start + 1);
}

// Reads one full line from the keyboard.
string readLine()
{
    string line;
    if (!getline(cin, line))
    {
        inputClosed = true;
        return "";
    }
    return line;
}

// Converts a text like "12" to the number 12. Returns false if it is not a whole number.
bool textToNumber(string text, int &number)
{
    text = trimSpaces(text);
    if (text == "" || text.length() > 6)
        return false;
    number = 0;
    for (int i = 0; i < (int)text.length(); i++)
    {
        if (text[i] < '0' || text[i] > '9')
            return false;
        number = number * 10 + (text[i] - '0');
    }
    return true;
}

// Converts a small non-negative number like 12 to the text "12".
string numberToText(int number)
{
    if (number == 0)
        return "0";
    string result = "";
    while (number > 0)
    {
        char digit = '0' + number % 10;
        result = digit + result;
        number = number / 10;
    }
    return result;
}

// Keeps asking until the user types a whole number between minValue and maxValue.
int readNumber(string question, int minValue, int maxValue)
{
    while (!inputClosed)
    {
        cout << question;
        string line = readLine();
        if (inputClosed)
            break;
        int number;
        if (textToNumber(line, number) && number >= minValue && number <= maxValue)
            return number;
        cout << "  Please enter a whole number from " << minValue
             << " to " << maxValue << ".\n";
    }
    return minValue;
}

// Returns 2 to the power of n (written by hand, no pow()).
int powerOfTwo(int n)
{
    int result = 1;
    for (int i = 0; i < n; i++)
        result = result * 2;
    return result;
}

// Returns the index of an input letter, or -1 if it is not an input.
int findInput(char name)
{
    for (int i = 0; i < inputCount; i++)
        if (inputNames[i] == name)
            return i;
    return -1;
}

// Sets the inputs to the 0/1 values of one row. Row 0 is all 0, the last row is all 1.
void setRowValues(int row)
{
    int number = row;
    for (int i = inputCount - 1; i >= 0; i--)
    {
        inputValues[i] = (number % 2 == 1);
        number = number / 2;
    }
}

// Gives the inputs the names A, B, C, D.
void setInputNames(int count)
{
    inputCount = count;
    for (int i = 0; i < count; i++)
        inputNames[i] = 'A' + i;
    rowCount = powerOfTwo(count);
}

// ======================================================================
//                              the gates
// ======================================================================

// Checks if a word is the name of a gate.
bool isGateName(string word)
{
    return word == "AND" || word == "OR" || word == "NOT" || word == "NAND"
        || word == "NOR" || word == "XOR" || word == "XNOR";
}

// Works out the output of a gate from its input values.
bool applyGate(string gate, bool values[], int count)
{
    if (gate == "NOT")
        return !values[0];

    bool allOnes = true;   // used by AND / NAND
    bool anyOne = false;   // used by OR / NOR
    int onesCount = 0;     // used by XOR / XNOR
    for (int i = 0; i < count; i++)
    {
        if (values[i])
        {
            anyOne = true;
            onesCount++;
        }
        else
        {
            allOnes = false;
        }
    }
    bool oddOnes = (onesCount % 2 == 1);

    if (gate == "AND")  return allOnes;
    if (gate == "NAND") return !allOnes;
    if (gate == "OR")   return anyOne;
    if (gate == "NOR")  return !anyOne;
    if (gate == "XOR")  return oddOnes;      // 1 when an odd number of inputs are 1
    return !oddOnes;                         // XNOR
}

// ======================================================================
//            the parser (recursive descent) - reads AND evaluates
// ======================================================================
//   orLevel   :=  andLevel { ("|" "+" "^") andLevel }
//   andLevel  :=  notLevel { ("&" "." "*") notLevel }
//   notLevel  :=  ("~" "!") notLevel  |  simplePart { "'" }
//   simplePart:=  input | 0 | 1 | "(" orLevel ")" | GATE "(" orLevel {"," orLevel} ")"

bool parseOrLevel();   // declared here because simplePart needs it

// Records the first mistake found in the expression.
void reportError(string message)
{
    if (!hasError)
    {
        hasError = true;
        errorMessage = message;
        errorPosition = position;
    }
}

// Moves the position past any spaces.
void skipSpaces()
{
    while (position < (int)formula.length() && formula[position] == ' ')
        position++;
}

// If the next character is the given symbol, skip it and return true.
bool matchSymbol(char symbol)
{
    skipSpaces();
    if (position < (int)formula.length() && formula[position] == symbol)
    {
        position++;
        return true;
    }
    return false;
}

// Reads the inputs of a gate written like NAND(A, B) and returns the gate output.
bool parseGateCall(string gate)
{
    if (!matchSymbol('('))
    {
        reportError("write the gate inputs in brackets, e.g. " + gate + "(A, B)");
        return false;
    }

    bool values[MAX_GATE_INPUTS];
    int count = 0;
    values[count] = parseOrLevel();
    count++;
    while (!hasError && matchSymbol(','))
    {
        if (count >= MAX_GATE_INPUTS)
        {
            reportError("a gate can have at most 10 inputs");
            return false;
        }
        values[count] = parseOrLevel();
        count++;
    }
    if (!hasError && !matchSymbol(')'))
        reportError("a closing bracket ')' is missing");

    if (gate == "NOT" && count != 1)
        reportError("NOT has exactly one input");
    else if (gate != "NOT" && count < 2)
        reportError(gate + " needs at least two inputs");

    if (hasError)
        return false;
    return applyGate(gate, values, count);
}

// Reads an input letter, a constant, a bracket, or a gate like NAND(A, B).
bool parseSimplePart()
{
    skipSpaces();
    if (position >= (int)formula.length())
    {
        reportError("the expression ends too early (something is missing)");
        return false;
    }

    char c = formula[position];
    if (c == '(')
    {
        position++;
        bool value = parseOrLevel();
        if (!matchSymbol(')'))
            reportError("a closing bracket ')' is missing");
        return value;
    }
    if (c == '0' || c == '1')
    {
        position++;
        return c == '1';
    }
    if (isLetter(c))
    {
        // read the whole word, for example "A" or "NAND"
        int wordStart = position;
        string word = "";
        while (position < (int)formula.length() && isLetter(formula[position]))
        {
            word += toCapital(formula[position]);
            position++;
        }

        if (word.length() == 1)
        {
            int index = findInput(word[0]);
            if (index == -1)
            {
                position = wordStart;
                reportError("'" + word + "' is not one of the inputs");
                return false;
            }
            return inputValues[index];
        }
        if (isGateName(word))
            return parseGateCall(word);

        position = wordStart;
        reportError("unknown word '" + word + "' (write A & B, not AB)");
        return false;
    }

    reportError(string("unexpected symbol '") + c + "'");
    return false;
}

// Reads NOT written before (~A, !A) or after (A') a part of the expression.
bool parseNotLevel()
{
    if (matchSymbol('~') || matchSymbol('!'))
    {
        bool value = parseNotLevel();
        return !value;
    }
    bool value = parseSimplePart();
    while (!hasError && matchSymbol('\''))
        value = !value;
    return value;
}

// Reads parts joined with AND (&, . or *).
bool parseAndLevel()
{
    bool left = parseNotLevel();
    while (!hasError && (matchSymbol('&') || matchSymbol('.') || matchSymbol('*')))
    {
        // read the right side first so it is always parsed
        bool right = parseNotLevel();
        left = left && right;
    }
    return left;
}

// Reads parts joined with OR (| or +) or XOR (^).
bool parseOrLevel()
{
    bool left = parseAndLevel();
    while (!hasError)
    {
        if (matchSymbol('|') || matchSymbol('+'))
        {
            bool right = parseAndLevel();
            left = left || right;
        }
        else if (matchSymbol('^'))
        {
            bool right = parseAndLevel();
            left = (left != right);
        }
        else
        {
            break;
        }
    }
    return left;
}

// Works out the value of an expression using the current input values.
bool evaluateExpression(string text)
{
    formula = text;
    position = 0;
    hasError = false;
    errorMessage = "";

    bool value = parseOrLevel();
    skipSpaces();
    if (!hasError && position < (int)formula.length())
        reportError(string("unexpected symbol '") + formula[position] + "'");
    return value;
}

// Checks if an expression is written correctly.
bool checkExpression(string text)
{
    setRowValues(0);
    evaluateExpression(text);
    return !hasError;
}

// Fills a truth table by evaluating the expression in every row.
void fillTableFromExpression(string text, bool table[])
{
    for (int row = 0; row < rowCount; row++)
    {
        setRowValues(row);
        table[row] = evaluateExpression(text);
    }
}

// ======================================================================
//                   printing the tables and the results
// ======================================================================

// Prints the truth table of one expression with a Bulb column.
void printTruthTable(string title, string expression, bool table[])
{
    cout << "\nTruth table of the " << title << " circuit:\n";
    cout << "  X = " << expression << "\n\n";

    cout << " Row |";
    for (int i = 0; i < inputCount; i++)
        cout << " " << inputNames[i] << " |";
    cout << "| X | Bulb\n";

    cout << "-----+";
    for (int i = 0; i < inputCount; i++)
        cout << "---+";
    cout << "+---+-----\n";

    for (int row = 0; row < rowCount; row++)
    {
        setRowValues(row);
        cout << " ";
        if (row + 1 < 10)
            cout << " ";
        cout << row + 1 << "  |";
        for (int i = 0; i < inputCount; i++)
            cout << " " << toBit(inputValues[i]) << " |";
        cout << "| " << toBit(table[row]) << " | ";
        if (table[row])
            cout << "ON";
        else
            cout << "off";
        cout << "\n";
    }
}

// Prints the input values of one row, like "A=1 B=0 C=1".
void printRowValues(int row)
{
    setRowValues(row);
    for (int i = 0; i < inputCount; i++)
    {
        if (i > 0)
            cout << " ";
        cout << inputNames[i] << "=" << toBit(inputValues[i]);
    }
}

// Lists the rows where the bulb is ON and returns how many there are.
int printOnRows(string title, bool table[])
{
    int onCount = 0;
    cout << "  Bulb ON for the " << title << " circuit:\n";
    for (int row = 0; row < rowCount; row++)
    {
        if (table[row])
        {
            cout << "    Row " << row + 1 << ": ";
            printRowValues(row);
            cout << "\n";
            onCount++;
        }
    }
    if (onCount == 0)
        cout << "    none - the bulb is never ON\n";
    return onCount;
}

// Says if a circuit is a tautology, unsatisfiable, or satisfiable.
// Returns true if it is a tautology or unsatisfiable (then a gate should change).
bool printCircuitType(string title, int onCount)
{
    cout << "  The " << title << " circuit is ";
    if (onCount == rowCount)
    {
        cout << "a TAUTOLOGY (the bulb is always ON).\n";
        return true;
    }
    if (onCount == 0)
    {
        cout << "UNSATISFIABLE (the bulb is never ON).\n";
        return true;
    }
    cout << "SATISFIABLE (ON in " << onCount << " of " << rowCount
         << " rows) - not a tautology.\n";
    return false;
}

// Prints both tables, the equivalence check and the ON rows.
// Returns true if the original circuit is a tautology or unsatisfiable.
bool printAnalysis()
{
    printTruthTable(toCapitalText(originalTitle), originalText, originalTable);
    printTruthTable("SIMPLIFIED", simplifiedText, simplifiedTable);

    cout << "\n================ RESULTS ================\n";

    // equivalence: the two columns must be equal in every row
    int differentCount = 0;
    for (int row = 0; row < rowCount; row++)
        if (originalTable[row] != simplifiedTable[row])
            differentCount++;

    if (differentCount == 0)
        cout << "EQUIVALENT: both circuits give the same output in all "
             << rowCount << " rows.\n";
    else
    {
        cout << "NOT EQUIVALENT: the outputs are different in "
             << differentCount << " row(s):\n";
        for (int row = 0; row < rowCount; row++)
        {
            if (originalTable[row] != simplifiedTable[row])
            {
                cout << "    Row " << row + 1 << ": ";
                printRowValues(row);
                cout << "  " << originalTitle << "=" << toBit(originalTable[row])
                     << " simplified=" << toBit(simplifiedTable[row]) << "\n";
            }
        }
        cout << "  -> check your hand simplification again.\n";
    }

    cout << "\nSatisfiability (when is the bulb ON?):\n";
    int originalOn = printOnRows(originalTitle, originalTable);
    int simplifiedOn = printOnRows("simplified", simplifiedTable);
    cout << "\n";
    bool needChange = printCircuitType(originalTitle, originalOn);
    printCircuitType("simplified", simplifiedOn);
    cout << "=========================================\n";
    return needChange;
}

// ======================================================================
//                     MODE 1: the assigned circuit
// ======================================================================
// !!! PLACEHOLDER - replace with the circuit from the sheet !!!
// Placeholder original:   X = (A . B) + (A . B') + (A' . C)
// Placeholder simplified: X = A + C

// The assigned circuit exactly as it is drawn (gate by gate).
bool assignedOriginal(bool A, bool B, bool C)
{
    bool gate1 = A && B;          // AND gate
    bool gate2 = A && !B;         // NOT on B, then AND gate
    bool gate3 = !A && C;         // NOT on A, then AND gate
    return gate1 || gate2 || gate3;   // OR gate drives the bulb
}

// The assigned circuit after simplifying it by hand.
bool assignedSimplified(bool A, bool B, bool C)
{
    (void)B;   // B is not needed after simplifying
    return A || C;
}

// Prints the hand simplification with the law used at each step.
void printAssignedSteps()
{
    cout << "\nHand simplification (law used at each step):\n";
    cout << "  X = A.B + A.B' + A'.C\n";
    cout << "    = A.(B + B') + A'.C      Distributive law\n";
    cout << "    = A.1 + A'.C             Complement law  (B + B' = 1)\n";
    cout << "    = A + A'.C               Identity law    (A.1 = A)\n";
    cout << "    = (A + A').(A + C)       Distributive law (+ over .)\n";
    cout << "    = 1.(A + C)              Complement law  (A + A' = 1)\n";
    cout << "    = A + C                  Identity law\n";
}

// Builds the tables of the assigned circuit and prints all the results.
void runAssignedMode()
{
    cout << "\n--- Assigned circuit ---\n";
    originalTitle = "original";
    setInputNames(3);
    originalText = "(A . B) + (A . B') + (A' . C)";
    simplifiedText = "A + C";

    printAssignedSteps();

    for (int row = 0; row < rowCount; row++)
    {
        setRowValues(row);
        bool A = inputValues[0];
        bool B = inputValues[1];
        bool C = inputValues[2];
        originalTable[row] = assignedOriginal(A, B, C);
        simplifiedTable[row] = assignedSimplified(A, B, C);
    }

    bool needChange = printAnalysis();
    if (!needChange)
        cout << "The original circuit is satisfiable and not a tautology,\n"
                "so no gate needs to be changed (step 6 is not needed).\n";
}

// ======================================================================
//                     MODE 2: the user's own circuit
// ======================================================================

// Prints how to type a circuit expression.
void printHelp()
{
    cout << "\nHow to type a circuit expression (inputs are A, B, C, D):\n";
    cout << "  NOT : ~A  !A  A'      AND : A & B  A . B  A * B\n";
    cout << "  OR  : A | B  A + B    XOR : A ^ B\n";
    cout << "  Gates: AND(A,B) OR(A,B) NOT(A) NAND(A,B) NOR(A,B) XOR(A,B) XNOR(A,B)\n";
    cout << "  Example: (A . B') + NAND(B, C)\n";
}

// Keeps asking until the user types a correct expression.
string readExpression(string question)
{
    while (!inputClosed)
    {
        cout << question;
        string line = trimSpaces(readLine());
        if (inputClosed)
            break;
        if (line == "")
        {
            cout << "  Please type an expression.\n";
            continue;
        }
        if (!checkExpression(line))
        {
            cout << "  Problem: " << errorMessage << ".\n";
            cout << "    " << line << "\n    ";
            for (int k = 0; k < errorPosition; k++)
                cout << ' ';
            cout << "^ here\n  Please try again.\n";
            continue;
        }
        return line;
    }
    return "";
}

// Keeps asking until the user types a gate type, and returns it in capitals.
string readGateType(int gateNumber)
{
    while (!inputClosed)
    {
        cout << "  Gate G" << gateNumber
             << " type (AND, OR, NOT, NAND, NOR, XOR, XNOR): ";
        string word = toCapitalText(trimSpaces(readLine()));
        if (inputClosed)
            break;
        if (isGateName(word))
            return word;
        cout << "    Unknown gate. Please type one of the names shown.\n";
    }
    return "AND";
}

// Asks for one input of a gate: a circuit input letter or an earlier gate (G1, G2...).
// Returns the expression text of that input.
string readGateInput(int gateNumber, int inputNumber, string gateExpressions[])
{
    while (!inputClosed)
    {
        cout << "    Input " << inputNumber << " of G" << gateNumber << " (";
        for (int i = 0; i < inputCount; i++)
            cout << inputNames[i] << " ";
        if (gateNumber > 1)
            cout << "or G1..G" << gateNumber - 1;
        cout << "): ";

        string answer = toCapitalText(trimSpaces(readLine()));
        if (inputClosed)
            break;

        if (answer.length() == 1 && findInput(answer[0]) != -1)
            return answer;

        if (answer.length() >= 2 && answer[0] == 'G')
        {
            int number;
            if (textToNumber(answer.substr(1), number) && number >= 1 && number < gateNumber)
                return gateExpressions[number - 1];
        }
        cout << "    Please type an input letter or an earlier gate like G1.\n";
    }
    return "A";
}

// Lets the user describe a circuit gate by gate and returns it as an expression.
string readCircuitGateByGate()
{
    cout << "Describe the gates level by level, starting next to the inputs.\n";
    cout << "The LAST gate is the one connected to the bulb.\n";
    int gateCount = readNumber("How many gates (1 to 15)? ", 1, MAX_GATES);

    string gateExpressions[MAX_GATES];
    for (int g = 1; g <= gateCount && !inputClosed; g++)
    {
        string type = readGateType(g);
        int gateInputs = 1;
        if (type != "NOT")
            gateInputs = readNumber("    How many inputs does G" + numberToText(g)
                                    + " have (2 to 4)? ", 2, 4);

        string text = type + "(";
        for (int k = 1; k <= gateInputs && !inputClosed; k++)
        {
            if (k > 1)
                text += ", ";
            text += readGateInput(g, k, gateExpressions);
        }
        text += ")";
        gateExpressions[g - 1] = text;
        cout << "    G" << g << " = " << text << "\n";
    }

    string result = gateExpressions[gateCount - 1];
    cout << "The circuit as an expression: X = " << result << "\n";
    return result;
}

// Asks how the user wants to enter a circuit, then reads it.
string readCircuit(string title)
{
    cout << "\nHow do you want to enter the " << title << " circuit?\n";
    cout << "  1. Type the expression\n";
    cout << "  2. Describe it gate by gate\n";
    int way = readNumber("Your choice: ", 1, 2);
    if (way == 1)
        return readExpression("X = ");
    return readCircuitGateByGate();
}

// Reads the original and simplified circuits, fills the tables and prints the analysis.
bool readAndAnalyse(string title)
{
    originalTitle = title;
    originalText = readCircuit(title);
    if (inputClosed)
        return false;
    cout << "\nNow enter YOUR hand-simplified expression to check it.";
    simplifiedText = readCircuit("simplified");
    if (inputClosed)
        return false;

    fillTableFromExpression(originalText, originalTable);
    fillTableFromExpression(simplifiedText, simplifiedTable);
    return printAnalysis();
}

// Asks the user for their circuit step by step and solves it.
void runUserMode()
{
    cout << "\n--- Your own circuit ---\n";
    printHelp();
    cout << "\n";
    int count = readNumber("How many inputs (1 to 4)? ", 1, MAX_INPUTS);
    setInputNames(count);
    cout << "The inputs are called:";
    for (int i = 0; i < inputCount; i++)
        cout << " " << inputNames[i];
    cout << "\n";

    bool needChange = readAndAnalyse("original");

    // step 6: a tautology or unsatisfiable circuit gets one gate changed
    int attempts = 0;
    while (needChange && !inputClosed && attempts < 5)
    {
        cout << "\nThe original circuit is a tautology or unsatisfiable.\n";
        cout << "Change ONE gate so the bulb is sometimes ON and sometimes off,\n";
        cout << "then enter the changed circuit and its simplification.\n";
        needChange = readAndAnalyse("changed");
        attempts++;
    }
}

// ======================================================================
//                                main
// ======================================================================

// Shows the menu and runs the mode the user picks.
int main()
{
    cout << "=============================================\n";
    cout << "  Task 2: Digital Logic Circuit Simplification\n";
    cout << "=============================================\n";

    while (!inputClosed)
    {
        cout << "\nMenu:\n";
        cout << "  1. Assigned circuit\n";
        cout << "  2. Enter my own circuit\n";
        cout << "  3. How to type a circuit\n";
        cout << "  0. Exit\n";
        int choice = readNumber("Your choice: ", 0, 3);
        if (inputClosed)
            break;

        if (choice == 1)
            runAssignedMode();
        else if (choice == 2)
            runUserMode();
        else if (choice == 3)
            printHelp();
        else
            break;
    }

    cout << "\nGoodbye!\n";
    return 0;
}
