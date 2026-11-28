// PHM114 - Discrete Mathematics - Milestone 2
// Task 1: Valid and Invalid Arguments
//
// The program builds the truth table of the premises and the conclusion,
// then says whether the formulas are satisfiable and whether the
// argument is valid or falsifiable.
//
// How to type formulas (symbols):
//   NOT  : ~  or  !
//   AND  : &
//   OR   : |
//   XOR  : ^
//   IF..THEN (implies) : ->
//   IFF (if and only if) : <->
//   Parentheses ( ) can be used and nested.
// Precedence (strongest first): NOT, AND, OR/XOR, ->, <->
//
// English words are also accepted:
//   not, and, or, xor, implies, iff, "if and only if", "if ... then ..."

#include <iostream>
#include <string>
using namespace std;

const int MAX_VARIABLES = 5;   // 5 variables -> 32 rows
const int MAX_PREMISES = 10;
const int MAX_ROWS = 32;       // 2 to the power of MAX_VARIABLES

// ---------------- variables (shared by the whole program) ----------------
char variableNames[MAX_VARIABLES];
bool variableValues[MAX_VARIABLES];
int variableCount = 0;

// ---------------- parser state ----------------
string formula;        // the formula being read (in symbols)
int position = 0;      // index of the next character to read
bool hasError = false; // becomes true when the formula has a mistake
string errorMessage;
int errorPosition = 0;

// ---------------- truth table results ----------------
string premiseText[MAX_PREMISES];
string conclusionText;
int premiseCount = 0;
int rowCount = 0;
bool premiseTable[MAX_ROWS][MAX_PREMISES];
bool conclusionTable[MAX_ROWS];

// true when the keyboard input has ended (so we never loop forever)
bool inputClosed = false;

// ======================================================================
//                         small helper functions
// ======================================================================

// Returns 'T' for true and 'F' for false.
char toTF(bool value)
{
    if (value)
        return 'T';
    return 'F';
}

// Logical implication: a -> b is false only when a is T and b is F.
bool implies(bool a, bool b)
{
    return !a || b;
}

// Logical biconditional: a <-> b is true when a and b are equal.
bool iff(bool a, bool b)
{
    return a == b;
}

// Exclusive or: true when exactly one of a, b is true.
bool exclusiveOr(bool a, bool b)
{
    return a != b;
}

// Checks if a character is a letter a-z or A-Z.
bool isLetter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

// Changes one capital letter to a small letter (other characters stay the same).
char toSmallLetter(char c)
{
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 'a';
    return c;
}

// Changes a whole text to small letters.
string toSmallText(string text)
{
    string result = "";
    for (int i = 0; i < (int)text.length(); i++)
        result += toSmallLetter(text[i]);
    return result;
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
    int start = 0;
    int end = (int)text.length() - 1;

    // skip spaces at the start and at the end
    while (start <= end && text[start] == ' ')
        start++;
    while (end >= start && text[end] == ' ')
        end--;

    if (start > end)
        return false;          // empty text
    if (end - start + 1 > 6)
        return false;          // too long, not a sensible number here

    number = 0;
    for (int i = start; i <= end; i++)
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

// Returns the index of a variable name, or -1 if it is not one of our variables.
int findVariable(char name)
{
    for (int i = 0; i < variableCount; i++)
        if (variableNames[i] == name)
            return i;
    return -1;
}

// Gives the variables their T/F values for one row of the truth table.
// Row 0 is all T, the last row is all F (like in the textbook).
void setRowValues(int row)
{
    int number = row;
    for (int i = variableCount - 1; i >= 0; i--)
    {
        variableValues[i] = (number % 2 == 0);   // remainder 0 means T
        number = number / 2;
    }
}

// Returns 2 to the power of n (written by hand, no pow()).
int powerOfTwo(int n)
{
    int result = 1;
    for (int i = 0; i < n; i++)
        result = result * 2;
    return result;
}

// ======================================================================
//            the parser (recursive descent) - reads AND evaluates
// ======================================================================
//   iffLevel     :=  impliesLevel  { "<->" impliesLevel }
//   impliesLevel :=  orLevel  [ "->" impliesLevel ]
//   orLevel      :=  andLevel { ("|" or "^") andLevel }
//   andLevel     :=  notLevel { "&" notLevel }
//   notLevel     :=  ("~" or "!") notLevel   |   simplePart
//   simplePart   :=  variable  |  "(" iffLevel ")"

bool parseIffLevel();   // declared here because simplePart needs it

// Records the first mistake found in the formula.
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

// If the next characters are the given symbol, skip over them and return true.
bool matchSymbol(string symbol)
{
    skipSpaces();
    int length = (int)symbol.length();
    if (position + length > (int)formula.length())
        return false;
    for (int i = 0; i < length; i++)
        if (formula[position + i] != symbol[i])
            return false;
    position += length;
    return true;
}

// Reads a variable or a formula in parentheses.
bool parseSimplePart()
{
    skipSpaces();
    if (position >= (int)formula.length())
    {
        reportError("the formula ends too early (something is missing)");
        return false;
    }

    char c = formula[position];
    if (c == '(')
    {
        position++;
        bool value = parseIffLevel();
        if (!matchSymbol(")"))
            reportError("a closing bracket ')' is missing");
        return value;
    }
    if (isLetter(c))
    {
        int index = findVariable(toSmallLetter(c));
        if (index == -1)
        {
            reportError(string("'") + c + "' is not one of the variables");
            return false;
        }
        position++;
        return variableValues[index];
    }

    reportError(string("unexpected symbol '") + c + "'");
    return false;
}

// Reads NOT (~ or !) followed by a part of the formula.
bool parseNotLevel()
{
    if (matchSymbol("~") || matchSymbol("!"))
    {
        bool value = parseNotLevel();
        return !value;
    }
    return parseSimplePart();
}

// Reads parts joined with AND (&).
bool parseAndLevel()
{
    bool left = parseNotLevel();
    while (!hasError && matchSymbol("&"))
    {
        // read the right side FIRST, so it is always parsed
        // (writing "left && parseNotLevel()" could skip reading it)
        bool right = parseNotLevel();
        left = left && right;
    }
    return left;
}

// Reads parts joined with OR (|) or XOR (^).
bool parseOrLevel()
{
    bool left = parseAndLevel();
    while (!hasError)
    {
        if (matchSymbol("|"))
        {
            bool right = parseAndLevel();
            left = left || right;
        }
        else if (matchSymbol("^"))
        {
            bool right = parseAndLevel();
            left = exclusiveOr(left, right);
        }
        else
        {
            break;
        }
    }
    return left;
}

// Reads an implication. p -> q -> r means p -> (q -> r).
bool parseImpliesLevel()
{
    bool left = parseOrLevel();
    skipSpaces();
    // "<->" also starts with '<', so we only accept "->" here
    if (!hasError && matchSymbol("->"))
    {
        bool right = parseImpliesLevel();
        return implies(left, right);
    }
    return left;
}

// Reads parts joined with IFF (<->). This is the weakest connective.
bool parseIffLevel()
{
    bool left = parseImpliesLevel();
    while (!hasError && matchSymbol("<->"))
    {
        bool right = parseImpliesLevel();
        left = iff(left, right);
    }
    return left;
}

// Works out the value of a formula using the current variable values.
bool evaluateFormula(string text)
{
    formula = text;
    position = 0;
    hasError = false;
    errorMessage = "";

    bool value = parseIffLevel();
    skipSpaces();
    if (!hasError && position < (int)formula.length())
        reportError(string("unexpected symbol '") + formula[position] + "'");
    return value;
}

// Checks if a formula is written correctly (returns true if it has no mistakes).
bool checkFormula(string text)
{
    setRowValues(0);
    evaluateFormula(text);
    return !hasError;
}

// ======================================================================
//                 English words  ->  symbols
// ======================================================================

// Turns English like "if p then q" into symbols like "( p ) -> ( q )".
// Returns false (and sets errorMessage) if a word is not understood.
bool translateEnglish(string sentence, string &result)
{
    string words[100];
    int wordCount = 0;
    string current = "";
    sentence = toSmallText(sentence);

    // split the sentence into words at the spaces
    for (int i = 0; i <= (int)sentence.length(); i++)
    {
        if (i == (int)sentence.length() || sentence[i] == ' ')
        {
            if (current != "")
            {
                if (wordCount >= 100)
                {
                    errorMessage = "the sentence is too long";
                    return false;
                }
                words[wordCount] = current;
                wordCount++;
                current = "";
            }
        }
        else
        {
            current += sentence[i];
        }
    }

    result = "";
    int openIfs = 0;   // how many "if" are still waiting for the end
    int i = 0;
    while (i < wordCount)
    {
        string w = words[i];
        if (w == "if" && i + 3 < wordCount && words[i + 1] == "and"
            && words[i + 2] == "only" && words[i + 3] == "if")
        {
            result += " <-> ";
            i += 4;
            continue;
        }

        if (w == "not")
            result += " ~ ";
        else if (w == "and")
            result += " & ";
        else if (w == "or")
            result += " | ";
        else if (w == "xor")
            result += " ^ ";
        else if (w == "implies")
            result += " -> ";
        else if (w == "iff")
            result += " <-> ";
        else if (w == "if")
        {
            result += " ( ";
            openIfs++;
        }
        else if (w == "then")
        {
            if (openIfs == 0)
            {
                errorMessage = "'then' was used without 'if'";
                return false;
            }
            result += " ) -> ( ";
        }
        else
        {
            // a word made only of letters must be a single variable letter
            bool allLetters = true;
            for (int k = 0; k < (int)w.length(); k++)
                if (!isLetter(w[k]))
                    allLetters = false;
            if (allLetters && w.length() > 1)
            {
                errorMessage = "I don't understand the word '" + w + "'";
                return false;
            }
            result += " " + w + " ";   // symbols like p->q or ~p are kept as they are
        }
        i++;
    }

    for (int k = 0; k < openIfs; k++)
        result += " )";
    return true;
}

// Removes extra spaces so a translated formula looks tidy, like "(p) -> (q)".
string tidySpaces(string text)
{
    string result = "";
    for (int i = 0; i < (int)text.length(); i++)
    {
        if (text[i] == ' ')
        {
            // keep one space, but no space right after '(' or '~'
            if (result != "" && result[result.length() - 1] != ' '
                && result[result.length() - 1] != '('
                && result[result.length() - 1] != '~')
                result += ' ';
        }
        else
        {
            // no space right before ')'
            if (text[i] == ')' && result != "" && result[result.length() - 1] == ' ')
                result = result.substr(0, result.length() - 1);
            result += text[i];
        }
    }
    if (result != "" && result[result.length() - 1] == ' ')
        result = result.substr(0, result.length() - 1);
    return result;
}

// Keeps asking until the user types a correct formula, and returns it in symbols.
string readFormula(string question)
{
    while (!inputClosed)
    {
        cout << question;
        string line = readLine();
        if (inputClosed)
            break;

        string symbols;
        if (!translateEnglish(line, symbols))
        {
            cout << "  Problem: " << errorMessage << ". Please try again.\n";
            continue;
        }
        symbols = tidySpaces(symbols);
        if (symbols == "")
        {
            cout << "  Please type a formula.\n";
            continue;
        }
        if (!checkFormula(symbols))
        {
            cout << "  Problem: " << errorMessage << ".\n";
            cout << "    " << symbols << "\n    ";
            for (int k = 0; k < errorPosition; k++)
                cout << ' ';
            cout << "^ here\n  Please try again.\n";
            continue;
        }
        if (toSmallText(tidySpaces(line)) != symbols)
            cout << "  Understood as: " << symbols << "\n";
        return symbols;
    }
    return "";
}

// ======================================================================
//                   printing the table and the results
// ======================================================================

// Prints the values of all variables in one row, like "p=T q=F r=T".
void printRowValues(int row)
{
    setRowValues(row);
    for (int i = 0; i < variableCount; i++)
    {
        if (i > 0)
            cout << " ";
        cout << variableNames[i] << "=" << toTF(variableValues[i]);
    }
}

// Checks if every premise is true in a row.
bool allPremisesTrue(int row)
{
    for (int i = 0; i < premiseCount; i++)
        if (!premiseTable[row][i])
            return false;
    return true;
}

// Prints the truth table with a note on the critical and counterexample rows.
void printTruthTable()
{
    cout << "\nFormulas:\n";
    for (int i = 0; i < premiseCount; i++)
        cout << "  P" << i + 1 << " : " << premiseText[i] << "\n";
    cout << "  C  : " << conclusionText << "   (conclusion)\n\n";

    // header line
    cout << " Row |";
    for (int i = 0; i < variableCount; i++)
        cout << " " << variableNames[i] << " |";
    cout << "|";
    for (int i = 0; i < premiseCount; i++)
    {
        cout << " P" << i + 1;
        if (i + 1 < 10)
            cout << " ";
        cout << "|";
    }
    cout << "| C | Note\n";

    // separator line
    cout << "-----+";
    for (int i = 0; i < variableCount; i++)
        cout << "---+";
    cout << "+";
    for (int i = 0; i < premiseCount; i++)
        cout << "----+";
    cout << "+---+-----------------\n";

    // one line for every row
    for (int row = 0; row < rowCount; row++)
    {
        setRowValues(row);
        cout << " ";
        if (row + 1 < 10)
            cout << " ";
        cout << row + 1 << "  |";
        for (int i = 0; i < variableCount; i++)
            cout << " " << toTF(variableValues[i]) << " |";
        cout << "|";
        for (int i = 0; i < premiseCount; i++)
            cout << " " << toTF(premiseTable[row][i]) << "  |";
        cout << "| " << toTF(conclusionTable[row]) << " |";

        if (allPremisesTrue(row))
        {
            if (conclusionTable[row])
                cout << " critical row";
            else
                cout << " critical row - COUNTEREXAMPLE";
        }
        cout << "\n";
    }
}

// Prints whether the formulas are satisfiable and whether the argument is valid.
void printResults()
{
    int criticalCount = 0;
    int counterexampleCount = 0;
    int firstSatisfyingRow = -1;        // premises AND conclusion all T
    int firstPremisesTrueRow = -1;      // premises all T

    for (int row = 0; row < rowCount; row++)
    {
        if (allPremisesTrue(row))
        {
            criticalCount++;
            if (firstPremisesTrueRow == -1)
                firstPremisesTrueRow = row;
            if (conclusionTable[row])
            {
                if (firstSatisfyingRow == -1)
                    firstSatisfyingRow = row;
            }
            else
            {
                counterexampleCount++;
            }
        }
    }

    cout << "\n================ RESULTS ================\n";

    // critical rows
    cout << "Critical rows (all premises are T): ";
    if (criticalCount == 0)
        cout << "none\n";
    else
    {
        cout << criticalCount << "\n";
        for (int row = 0; row < rowCount; row++)
        {
            if (allPremisesTrue(row))
            {
                cout << "  Row " << row + 1 << ": ";
                printRowValues(row);
                cout << "  -> conclusion is " << toTF(conclusionTable[row]) << "\n";
            }
        }
    }

    // satisfiability
    cout << "\nSatisfiability:\n";
    cout << "  Premises + conclusion together: ";
    if (firstSatisfyingRow != -1)
    {
        cout << "SATISFIABLE (e.g. row " << firstSatisfyingRow + 1 << ": ";
        printRowValues(firstSatisfyingRow);
        cout << ")\n";
    }
    else
        cout << "NOT SATISFIABLE (no row makes all of them T)\n";

    cout << "  Premises alone:                 ";
    if (firstPremisesTrueRow != -1)
        cout << "SATISFIABLE (e.g. row " << firstPremisesTrueRow + 1 << ")\n";
    else
        cout << "NOT SATISFIABLE\n";

    // validity
    cout << "\nValidity:\n";
    if (counterexampleCount == 0)
    {
        cout << "  The argument is VALID.\n";
        if (criticalCount == 0)
            cout << "  (The premises are never all T together, so there is no"
                    " row that can break the argument.)\n";
        else
            cout << "  In every critical row the conclusion is also T.\n";
    }
    else
    {
        cout << "  The argument is FALSIFIABLE (invalid).\n";
        cout << "  Counterexample row(s) - all premises T but conclusion F:\n";
        for (int row = 0; row < rowCount; row++)
        {
            if (allPremisesTrue(row) && !conclusionTable[row])
            {
                cout << "  Row " << row + 1 << ": ";
                printRowValues(row);
                cout << "\n";
            }
        }
    }
    cout << "=========================================\n";
}

// ======================================================================
//                     MODE 1: the assigned argument
// ======================================================================
// !!! PLACEHOLDER - replace these with the argument from the sheet !!!
// Placeholder argument:   P1: p -> q    P2: q -> r    C: p -> r

// Premise 1 of the assigned argument.
bool assignedPremise1(bool p, bool q, bool r)
{
    (void)r;   // r is not used in this premise
    return implies(p, q);
}

// Premise 2 of the assigned argument.
bool assignedPremise2(bool p, bool q, bool r)
{
    (void)p;   // p is not used in this premise
    return implies(q, r);
}

// Conclusion of the assigned argument.
bool assignedConclusion(bool p, bool q, bool r)
{
    (void)q;   // q is not used in the conclusion
    return implies(p, r);
}

// Builds and prints the truth table of the assigned argument.
void runAssignedMode()
{
    cout << "\n--- Assigned argument ---\n";

    variableCount = 3;
    variableNames[0] = 'p';
    variableNames[1] = 'q';
    variableNames[2] = 'r';

    premiseCount = 2;
    premiseText[0] = "p -> q";
    premiseText[1] = "q -> r";
    conclusionText = "p -> r";

    rowCount = powerOfTwo(variableCount);
    for (int row = 0; row < rowCount; row++)
    {
        setRowValues(row);
        bool p = variableValues[0];
        bool q = variableValues[1];
        bool r = variableValues[2];
        premiseTable[row][0] = assignedPremise1(p, q, r);
        premiseTable[row][1] = assignedPremise2(p, q, r);
        conclusionTable[row] = assignedConclusion(p, q, r);
    }

    printTruthTable();
    printResults();
}

// ======================================================================
//                     MODE 2: the user's own argument
// ======================================================================

// Prints how to type formulas.
void printHelp()
{
    cout << "\nHow to type a formula:\n";
    cout << "  NOT : ~ or !      AND : &      OR : |      XOR : ^\n";
    cout << "  IMPLIES : ->      IFF : <->    brackets ( ) are allowed\n";
    cout << "  Example: (p & ~q) -> r\n";
    cout << "English is also accepted, for example:\n";
    cout << "  if p then q        not p or q        p and q\n";
    cout << "  p iff q            p if and only if q\n";
}

// Asks for one variable name that is a single letter and not used yet.
char readVariableName(int number)
{
    while (!inputClosed)
    {
        cout << "Name of variable " << number << " (one letter, e.g. p): ";
        string line = tidySpaces(readLine());
        if (inputClosed)
            break;

        if (line.length() != 1 || !isLetter(line[0]))
        {
            cout << "  Please type exactly one letter.\n";
            continue;
        }
        char name = toSmallLetter(line[0]);
        if (findVariable(name) != -1)
        {
            cout << "  '" << name << "' is already used. Choose another letter.\n";
            continue;
        }
        return name;
    }
    return '?';
}

// Asks the user for their argument step by step, then solves it.
void runUserMode()
{
    cout << "\n--- Your own argument ---\n";
    printHelp();
    cout << "\n";

    variableCount = 0;
    int count = readNumber("How many variables (1 to 5)? ", 1, MAX_VARIABLES);
    for (int i = 0; i < count && !inputClosed; i++)
    {
        variableNames[i] = readVariableName(i + 1);
        variableCount = i + 1;
    }

    premiseCount = readNumber("How many premises (1 to 10)? ", 1, MAX_PREMISES);
    for (int i = 0; i < premiseCount && !inputClosed; i++)
        premiseText[i] = readFormula("Premise " + numberToText(i + 1) + ": ");
    conclusionText = readFormula("Conclusion: ");

    if (inputClosed)
        return;

    // fill the truth table using the parser
    rowCount = powerOfTwo(variableCount);
    for (int row = 0; row < rowCount; row++)
    {
        for (int i = 0; i < premiseCount; i++)
        {
            setRowValues(row);
            premiseTable[row][i] = evaluateFormula(premiseText[i]);
        }
        setRowValues(row);
        conclusionTable[row] = evaluateFormula(conclusionText);
    }

    printTruthTable();
    printResults();
}

// ======================================================================
//                                main
// ======================================================================

// Shows the menu and runs the mode the user picks.
int main()
{
    cout << "=============================================\n";
    cout << "  Task 1: Valid and Invalid Arguments\n";
    cout << "=============================================\n";

    while (!inputClosed)
    {
        cout << "\nMenu:\n";
        cout << "  1. Assigned argument\n";
        cout << "  2. Enter my own argument\n";
        cout << "  3. How to type formulas\n";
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
