// PHM114 - Discrete Mathematics - Milestone 2
// Task 3: Affine Cipher - Ciphering and Deciphering
//
// Alphabet: the 26 letters A-Z (A=0, B=1, ..., Z=25), so m = 26.
//   Ciphering:   C = (a * P + b) mod 26
//   Deciphering: P = a^-1 * (C - b) mod 26
// The key a must have gcd(a, 26) = 1, otherwise a^-1 does not exist.
// Small letters stay small, capital letters stay capital.
// Spaces, digits and punctuation are kept as they are (not ciphered).

#include <iostream>
#include <string>
using namespace std;

const int ALPHABET_SIZE = 26;   // m

bool inputClosed = false;

// ======================================================================
//                         small helper functions
// ======================================================================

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

// Converts a text like "-12" to the number -12. Returns false if it is not a whole number.
bool textToInteger(string text, int &number)
{
    text = trimSpaces(text);
    if (text == "")
        return false;

    bool negative = false;
    int start = 0;
    if (text[0] == '-' || text[0] == '+')
    {
        negative = (text[0] == '-');
        start = 1;
    }
    if (start >= (int)text.length() || (int)text.length() - start > 6)
        return false;

    number = 0;
    for (int i = start; i < (int)text.length(); i++)
    {
        if (text[i] < '0' || text[i] > '9')
            return false;
        number = number * 10 + (text[i] - '0');
    }
    if (negative)
        number = -number;
    return true;
}

// Prints a number right-aligned in a column that is "width" characters wide.
void printPadded(int number, int width)
{
    // count how many characters the number needs (with a '-' sign)
    int length = 1;
    int rest = number;
    if (rest < 0)
    {
        length++;
        rest = -rest;
    }
    while (rest >= 10)
    {
        length++;
        rest = rest / 10;
    }
    for (int i = length; i < width; i++)
        cout << ' ';
    cout << number;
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
        if (textToInteger(line, number) && number >= minValue && number <= maxValue)
            return number;
        cout << "  Please enter a whole number from " << minValue
             << " to " << maxValue << ".\n";
    }
    return minValue;
}

// Returns x mod m as a number from 0 to m-1, also when x is negative.
// (In C++, -3 % 26 gives -3, so we add 26 to get 23.)
int positiveMod(int x, int m)
{
    int remainder = x % m;
    if (remainder < 0)
        remainder = remainder + m;
    return remainder;
}

// Finds the greatest common divisor with the Euclidean algorithm.
int gcd(int a, int b)
{
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b != 0)
    {
        int remainder = a % b;
        a = b;
        b = remainder;
    }
    return a;
}

// Finds a^-1 mod m with the extended Euclidean algorithm and prints the steps.
// Returns -1 if there is no inverse (when gcd(a, m) is not 1).
int modularInverse(int a, int m, bool showSteps)
{
    // we keep:  oldR = oldS * a (mod m)   and   r = s * a (mod m)
    // start with m (coefficient 0) and a (coefficient 1)
    int oldR = m;
    int r = positiveMod(a, m);
    int oldS = 0;
    int s = 1;

    if (showSteps)
    {
        cout << "\nFinding a^-1 with the extended Euclidean algorithm:\n";
        cout << "  quotient | remainder | coefficient\n";
        cout << "  ---------+-----------+------------\n";
        cout << "         - |";
        printPadded(oldR, 10);
        cout << " |";
        printPadded(oldS, 11);
        cout << "\n         - |";
        printPadded(r, 10);
        cout << " |";
        printPadded(s, 11);
        cout << "\n";
    }

    while (r != 0)
    {
        int quotient = oldR / r;

        int newR = oldR - quotient * r;
        oldR = r;
        r = newR;

        int newS = oldS - quotient * s;
        oldS = s;
        s = newS;

        if (showSteps)
        {
            cout << "  ";
            printPadded(quotient, 8);
            cout << " |";
            printPadded(r, 10);
            cout << " |";
            printPadded(s, 11);
            cout << "\n";
        }
    }

    // oldR is now gcd(a, m)
    if (oldR != 1)
        return -1;

    int inverse = positiveMod(oldS, m);
    if (showSteps)
        cout << "  Last non-zero remainder is 1, its coefficient is " << oldS
             << "  ->  a^-1 = " << oldS << " mod " << m << " = " << inverse << "\n";
    return inverse;
}

// ======================================================================
//                           letters and numbers
// ======================================================================

// Turns a letter into its number (A=0 ... Z=25). Returns -1 if it is not a letter.
int letterToNumber(char c)
{
    if (c >= 'A' && c <= 'Z')
        return c - 'A';
    if (c >= 'a' && c <= 'z')
        return c - 'a';
    return -1;
}

// Turns a number 0..25 back into a letter, small or capital like the original.
char numberToLetter(int number, bool smallLetter)
{
    if (smallLetter)
        return 'a' + number;
    return 'A' + number;
}

// Checks if a character is a small letter.
bool isSmallLetter(char c)
{
    return c >= 'a' && c <= 'z';
}

// Checks if a text has at least one letter in it.
bool hasLetter(string text)
{
    for (int i = 0; i < (int)text.length(); i++)
        if (letterToNumber(text[i]) != -1)
            return true;
    return false;
}

// ======================================================================
//                       ciphering and deciphering
// ======================================================================

// Ciphers a message with C = (a*P + b) mod 26 and prints a table of each letter.
string encryptMessage(string message, int keyA, int keyB, bool showTable)
{
    string cipherText = "";
    if (showTable)
    {
        cout << "\nCiphering, C = (" << keyA << " * P + " << keyB << ") mod 26:\n";
        cout << "  Letter |  P  | a*P+b |  C  | Cipher\n";
        cout << "  -------+-----+-------+-----+-------\n";
    }

    for (int i = 0; i < (int)message.length(); i++)
    {
        char letter = message[i];
        int P = letterToNumber(letter);
        if (P == -1)
        {
            cipherText += letter;   // not a letter: keep it as it is
            continue;
        }

        int value = keyA * P + keyB;
        int C = positiveMod(value, ALPHABET_SIZE);
        char cipherLetter = numberToLetter(C, isSmallLetter(letter));
        cipherText += cipherLetter;

        if (showTable)
        {
            cout << "     " << letter << "  |";
            printPadded(P, 4);
            cout << " |";
            printPadded(value, 6);
            cout << " |";
            printPadded(C, 4);
            cout << " |   " << cipherLetter << "\n";
        }
    }
    return cipherText;
}

// Deciphers a message with P = a^-1 * (C - b) mod 26 and prints a table of each letter.
string decryptMessage(string cipherText, int inverseA, int keyB, bool showTable)
{
    string plainText = "";
    if (showTable)
    {
        cout << "\nDeciphering, P = " << inverseA << " * (C - " << keyB << ") mod 26:\n";
        cout << "  Cipher |  C  | C-b | a^-1*(C-b) |  P  | Letter\n";
        cout << "  -------+-----+-----+------------+-----+-------\n";
    }

    for (int i = 0; i < (int)cipherText.length(); i++)
    {
        char letter = cipherText[i];
        int C = letterToNumber(letter);
        if (C == -1)
        {
            plainText += letter;
            continue;
        }

        int difference = C - keyB;          // can be negative
        int value = inverseA * difference;
        int P = positiveMod(value, ALPHABET_SIZE);
        char plainLetter = numberToLetter(P, isSmallLetter(letter));
        plainText += plainLetter;

        if (showTable)
        {
            cout << "     " << letter << "  |";
            printPadded(C, 4);
            cout << " |";
            printPadded(difference, 4);
            cout << " |";
            printPadded(value, 11);
            cout << " |";
            printPadded(P, 4);
            cout << " |   " << plainLetter << "\n";
        }
    }
    return plainText;
}

// ======================================================================
//                           reading the keys
// ======================================================================

// Explains why a key a with gcd(a, 26) > 1 cannot be used.
void explainBadKey(int keyA)
{
    int g = gcd(keyA, ALPHABET_SIZE);
    int otherLetter = ALPHABET_SIZE / g;   // this letter gives the same cipher as A
    cout << "  Invalid key: gcd(" << keyA << ", 26) = " << g << ", not 1.\n";
    cout << "  So a has no inverse mod 26, and different letters get the same\n";
    cout << "  cipher letter (for example A (P=0) and " << numberToLetter(otherLetter, false)
         << " (P=" << otherLetter << ") are ciphered the same way),\n";
    cout << "  which means the message could not be deciphered.\n";
    cout << "  Valid values of a: 1 3 5 7 9 11 15 17 19 21 23 25\n";
}

// Keeps asking for key a until gcd(a, 26) = 1. Returns a reduced to 0..25.
int readKeyA(string question)
{
    while (!inputClosed)
    {
        int keyA = readNumber(question, -100000, 100000);
        if (inputClosed)
            break;
        keyA = positiveMod(keyA, ALPHABET_SIZE);
        if (gcd(keyA, ALPHABET_SIZE) == 1)
            return keyA;
        explainBadKey(keyA);
    }
    return 1;
}

// Reads key b and reduces it to 0..25.
int readKeyB(string question)
{
    int keyB = readNumber(question, -100000, 100000);
    return positiveMod(keyB, ALPHABET_SIZE);
}

// Keeps asking until the user types a message with at least one letter.
string readMessage(string question)
{
    while (!inputClosed)
    {
        cout << question;
        string message = readLine();
        if (inputClosed)
            break;
        if (hasLetter(message))
            return message;
        cout << "  The message must contain at least one letter A-Z.\n";
    }
    return "";
}

// ======================================================================
//                     MODE 1: the assigned message
// ======================================================================
// !!! PLACEHOLDER - replace with the message and keys from the sheet !!!

// Returns the assigned message.
string assignedMessage()
{
    return "HELLO WORLD";
}

// Returns the assigned key a.
int assignedKeyA()
{
    return 5;
}

// Returns the assigned key b.
int assignedKeyB()
{
    return 8;
}

// Ciphers the assigned message, finds a^-1, then deciphers it back.
void runAssignedMode()
{
    string message = assignedMessage();
    int keyA = assignedKeyA();
    int keyB = assignedKeyB();

    cout << "\n--- Assigned message ---\n";
    cout << "Message: " << message << "\n";
    cout << "Keys:    a = " << keyA << ", b = " << keyB << "   (m = 26)\n";
    cout << "Check:   gcd(" << keyA << ", 26) = " << gcd(keyA, ALPHABET_SIZE);
    if (gcd(keyA, ALPHABET_SIZE) != 1)
    {
        cout << "\n";
        explainBadKey(keyA);
        return;
    }
    cout << "  -> the key is valid.\n";

    string cipherText = encryptMessage(message, keyA, keyB, true);
    cout << "\nCiphered message: " << cipherText << "\n";

    int inverseA = modularInverse(keyA, ALPHABET_SIZE, true);
    cout << "Check: " << keyA << " * " << inverseA << " = " << keyA * inverseA
         << " = " << positiveMod(keyA * inverseA, ALPHABET_SIZE) << " (mod 26)\n";
    cout << "Deciphering keys: a^-1 = " << inverseA << ", b = " << keyB << "\n";

    string plainText = decryptMessage(cipherText, inverseA, keyB, true);
    cout << "\nDeciphered message: " << plainText << "\n";
    if (plainText == message)
        cout << "It matches the original message.\n";
    else
        cout << "WARNING: it does not match the original message!\n";
}

// ======================================================================
//                     MODE 2: the user's own message
// ======================================================================

// Asks for a message and keys, ciphers it, and gives the deciphering keys.
void runEncryptMode()
{
    cout << "\n--- Cipher a message ---\n";
    string message = readMessage("Enter the message: ");
    int keyA = readKeyA("Enter key a (gcd(a, 26) must be 1): ");
    int keyB = readKeyB("Enter key b: ");
    if (inputClosed)
        return;

    cout << "Using a = " << keyA << ", b = " << keyB << " (reduced mod 26)\n";
    string cipherText = encryptMessage(message, keyA, keyB, true);
    cout << "\nCiphered message: " << cipherText << "\n";

    int inverseA = modularInverse(keyA, ALPHABET_SIZE, true);
    cout << "Deciphering keys: a^-1 = " << inverseA << ", b = " << keyB << "\n";
}

// Asks for a ciphered message and the keys, then deciphers it.
void runDecryptMode()
{
    cout << "\n--- Decipher a message ---\n";
    string cipherText = readMessage("Enter the ciphered message: ");
    if (inputClosed)
        return;

    cout << "Which key do you have?\n";
    cout << "  1. The ciphering key a (the program finds a^-1)\n";
    cout << "  2. The deciphering key a^-1 directly\n";
    int choice = readNumber("Your choice: ", 1, 2);

    int inverseA;
    if (choice == 1)
    {
        int keyA = readKeyA("Enter key a: ");
        inverseA = modularInverse(keyA, ALPHABET_SIZE, true);
    }
    else
    {
        // a^-1 must also have gcd 1 with 26
        inverseA = readKeyA("Enter a^-1: ");
    }
    int keyB = readKeyB("Enter key b: ");
    if (inputClosed)
        return;

    string plainText = decryptMessage(cipherText, inverseA, keyB, true);
    cout << "\nDeciphered message: " << plainText << "\n";
}

// ======================================================================
//                                main
// ======================================================================

// Shows the menu and runs the mode the user picks.
int main()
{
    cout << "=============================================\n";
    cout << "  Task 3: Affine Cipher  (alphabet A-Z, m = 26)\n";
    cout << "=============================================\n";

    while (!inputClosed)
    {
        cout << "\nMenu:\n";
        cout << "  1. Assigned message (cipher and decipher)\n";
        cout << "  2. Cipher my own message\n";
        cout << "  3. Decipher a ciphered message\n";
        cout << "  0. Exit\n";
        int choice = readNumber("Your choice: ", 0, 3);
        if (inputClosed)
            break;

        if (choice == 1)
            runAssignedMode();
        else if (choice == 2)
            runEncryptMode();
        else if (choice == 3)
            runDecryptMode();
        else
            break;
    }

    cout << "\nGoodbye!\n";
    return 0;
}
