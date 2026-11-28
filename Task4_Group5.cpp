// PHM114 - Discrete Mathematics - Milestone 2
// Task 4: Greatest Common Divisor (GCD) and Least Common Multiple (LCM)
//
// The GCD and LCM of a set of integers are found in two different ways:
//   Way 1: the Euclidean algorithm (repeated mod)
//          gcd(a, b, c) = gcd(gcd(a, b), c)
//          lcm(a, b)    = |a * b| / gcd(a, b)
//   Way 2: prime factorization
//          GCD = product of the common primes with the SMALLEST powers
//          LCM = product of all the primes with the BIGGEST powers
// Then the number of steps of each way is compared.
//
// Negative numbers: the sign does not change divisors, so |n| is used.
// Zero: gcd(0, n) = |n|, and the LCM of a set that contains 0 is 0.

#include <iostream>
#include <string>
using namespace std;

const int MAX_NUMBERS = 10;
const int MAX_FACTORS = 20;                       // distinct primes per number
const long long LIMIT = 1000000000000000000LL;   // 10^18, to avoid overflow
const int MAX_VALUE = 1000000;                    // biggest number allowed

int numbers[MAX_NUMBERS];
int numberCount = 0;
bool showSteps = true;

// prime factorization of every number
long long factorPrimes[MAX_NUMBERS][MAX_FACTORS];
int factorPowers[MAX_NUMBERS][MAX_FACTORS];
int factorCounts[MAX_NUMBERS];

bool inputClosed = false;

// ======================================================================
//                         small helper functions
// ======================================================================

// Returns the absolute value of a number (written by hand, no abs()).
long long absoluteValue(long long x)
{
    if (x < 0)
        return -x;
    return x;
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
    if (start >= (int)text.length() || (int)text.length() - start > 7)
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
        if (textToInteger(line, number) && number >= minValue && number <= maxValue)
            return number;
        cout << "  Please enter a whole number from " << minValue
             << " to " << maxValue << ".\n";
    }
    return minValue;
}

// Prints the numbers of the set like "84, 120, 300".
void printNumberList()
{
    for (int i = 0; i < numberCount; i++)
    {
        if (i > 0)
            cout << ", ";
        cout << numbers[i];
    }
}

// Checks if the set has a zero in it.
bool hasZero()
{
    for (int i = 0; i < numberCount; i++)
        if (numbers[i] == 0)
            return true;
    return false;
}

// Checks if every number of the set is zero.
bool allZero()
{
    for (int i = 0; i < numberCount; i++)
        if (numbers[i] != 0)
            return false;
    return true;
}

// ======================================================================
//                    WAY 1: the Euclidean algorithm
// ======================================================================

// Finds gcd(a, b) by repeated mod and adds the number of mod steps to "steps".
long long euclidGcd(long long a, long long b, int &steps)
{
    a = absoluteValue(a);
    b = absoluteValue(b);
    if (a < b)
    {
        // put the bigger number first (this swap is not counted as a step)
        long long temp = a;
        a = b;
        b = temp;
    }
    while (b != 0)
    {
        long long quotient = a / b;
        long long remainder = a % b;
        steps++;
        if (showSteps)
            cout << "    " << a << " = " << quotient << " x " << b
                 << " + " << remainder << "\n";
        a = b;
        b = remainder;
    }
    return a;
}

// Finds the GCD of the whole set with gcd(a, b, c) = gcd(gcd(a, b), c).
long long gcdOfSetEuclid(int &steps)
{
    long long result = absoluteValue(numbers[0]);
    for (int i = 1; i < numberCount; i++)
    {
        long long before = result;
        if (showSteps)
            cout << "  gcd(" << before << ", " << absoluteValue(numbers[i]) << "):\n";
        result = euclidGcd(result, numbers[i], steps);
        if (showSteps)
            cout << "  -> gcd(" << before << ", " << absoluteValue(numbers[i])
                 << ") = " << result << "\n";
    }
    return result;
}

// Finds the LCM of the whole set with lcm(a, b) = |a * b| / gcd(a, b).
// Sets tooBig to true if the answer does not fit in a long long.
long long lcmOfSetEuclid(int &steps, bool &tooBig)
{
    tooBig = false;
    if (hasZero())
        return 0;

    long long result = absoluteValue(numbers[0]);
    for (int i = 1; i < numberCount; i++)
    {
        long long next = absoluteValue(numbers[i]);
        if (showSteps)
            cout << "  gcd(" << result << ", " << next << "):\n";
        long long g = euclidGcd(result, next, steps);

        // divide first, then multiply, so the numbers stay small
        long long factor = next / g;
        if (result > LIMIT / factor)
        {
            tooBig = true;
            return 0;
        }
        if (showSteps)
            cout << "  -> lcm(" << result << ", " << next << ") = " << result
                 << " x " << next << " / " << g << " = " << result * factor << "\n";
        result = result * factor;
    }
    return result;
}

// ======================================================================
//                    WAY 2: prime factorization
// ======================================================================

// Splits n (n >= 1) into prime factors by trying divisors 2, 3, 4, ... up to sqrt(n).
// Adds the number of division tests to "steps".
void factorize(int index, long long n, int &steps)
{
    int count = 0;
    long long divisor = 2;
    while (divisor * divisor <= n)
    {
        steps++;   // one test: does divisor divide n?
        if (n % divisor == 0)
        {
            factorPrimes[index][count] = divisor;
            factorPowers[index][count] = 0;
            while (n % divisor == 0)
            {
                n = n / divisor;
                factorPowers[index][count]++;
                steps++;
            }
            count++;
        }
        divisor++;
    }
    if (n > 1)   // what is left is a prime
    {
        factorPrimes[index][count] = n;
        factorPowers[index][count] = 1;
        count++;
    }
    factorCounts[index] = count;
}

// Prints one factorization like "84 = 2^2 x 3 x 7".
void printFactorization(int index)
{
    cout << "    " << absoluteValue(numbers[index]) << " = ";
    if (factorCounts[index] == 0)
    {
        cout << "1 (no prime factors)\n";
        return;
    }
    for (int k = 0; k < factorCounts[index]; k++)
    {
        if (k > 0)
            cout << " x ";
        cout << factorPrimes[index][k];
        if (factorPowers[index][k] > 1)
            cout << "^" << factorPowers[index][k];
    }
    cout << "\n";
}

// Factorizes every non-zero number of the set and returns the number of steps.
int factorizeAll()
{
    int steps = 0;
    cout << "  Prime factorizations:\n";
    for (int i = 0; i < numberCount; i++)
    {
        if (numbers[i] == 0)
        {
            factorCounts[i] = 0;
            cout << "    0 has no factorization (it is skipped)\n";
            continue;
        }
        factorize(i, absoluteValue(numbers[i]), steps);
        printFactorization(i);
    }
    return steps;
}

// Returns the power of a prime inside number "index" (0 if the prime is not there).
int findPower(int index, long long prime)
{
    for (int k = 0; k < factorCounts[index]; k++)
        if (factorPrimes[index][k] == prime)
            return factorPowers[index][k];
    return 0;
}

// Returns base to the power of exponent (written by hand, no pow()).
// Sets tooBig to true if the answer does not fit.
long long power(long long base, int exponent, bool &tooBig)
{
    long long result = 1;
    for (int i = 0; i < exponent; i++)
    {
        if (result > LIMIT / base)
        {
            tooBig = true;
            return 0;
        }
        result = result * base;
    }
    return result;
}

// GCD = product of the common primes, each with its SMALLEST power.
long long gcdByFactorization()
{
    // find the first non-zero number (zeros do not limit the GCD)
    int first = -1;
    for (int i = 0; i < numberCount && first == -1; i++)
        if (numbers[i] != 0)
            first = i;
    if (first == -1)
        return 0;

    long long result = 1;
    bool tooBig = false;
    if (showSteps)
        cout << "  GCD: take each prime with its SMALLEST power:\n";

    for (int k = 0; k < factorCounts[first]; k++)
    {
        long long prime = factorPrimes[first][k];
        int smallest = factorPowers[first][k];
        for (int i = 0; i < numberCount; i++)
        {
            if (numbers[i] == 0)
                continue;
            int p = findPower(i, prime);
            if (p < smallest)
                smallest = p;
        }
        if (showSteps)
            cout << "    prime " << prime << ": smallest power = " << smallest << "\n";
        result = result * power(prime, smallest, tooBig);
    }
    if (showSteps && factorCounts[first] == 0)
        cout << "    no common primes\n";
    return result;
}

// LCM = product of all the primes, each with its BIGGEST power.
long long lcmByFactorization(bool &tooBig)
{
    tooBig = false;
    if (hasZero())
        return 0;

    // collect every different prime that appears in any number
    long long allPrimes[MAX_NUMBERS * MAX_FACTORS];
    int primeCount = 0;
    for (int i = 0; i < numberCount; i++)
    {
        for (int k = 0; k < factorCounts[i]; k++)
        {
            bool alreadyThere = false;
            for (int j = 0; j < primeCount; j++)
                if (allPrimes[j] == factorPrimes[i][k])
                    alreadyThere = true;
            if (!alreadyThere)
            {
                allPrimes[primeCount] = factorPrimes[i][k];
                primeCount++;
            }
        }
    }

    if (showSteps)
        cout << "  LCM: take each prime with its BIGGEST power:\n";
    long long result = 1;
    for (int j = 0; j < primeCount; j++)
    {
        int biggest = 0;
        for (int i = 0; i < numberCount; i++)
        {
            int p = findPower(i, allPrimes[j]);
            if (p > biggest)
                biggest = p;
        }
        if (showSteps)
            cout << "    prime " << allPrimes[j] << ": biggest power = " << biggest << "\n";

        long long part = power(allPrimes[j], biggest, tooBig);
        if (tooBig || result > LIMIT / part)
        {
            tooBig = true;
            return 0;
        }
        result = result * part;
    }
    return result;
}

// ======================================================================
//                   solving the problem and comparing
// ======================================================================

// Prints a result, or a message if the answer was too big.
void printValue(long long value, bool tooBig)
{
    if (tooBig)
        cout << "too big to show";
    else
        cout << value;
}

// Prints one line of the comparison, like "Euclid:  GCD = 12, LCM = 4200  (9 steps)".
void printMethodLine(string name, bool findGcd, bool findLcm, long long gcdValue,
                     long long lcmValue, bool lcmTooBig, int steps)
{
    cout << "  " << name;
    if (findGcd)
        cout << "GCD = " << gcdValue;
    if (findGcd && findLcm)
        cout << ", ";
    if (findLcm)
    {
        cout << "LCM = ";
        printValue(lcmValue, lcmTooBig);
    }
    cout << "   (" << steps << " steps)\n";
}

// Explains which way needed fewer steps and why.
void explainComparison(int euclidSteps, int factorSteps)
{
    cout << "\nWhich way is faster?\n";
    if (euclidSteps <= factorSteps)
    {
        cout << "  The Euclidean algorithm needed fewer steps (" << euclidSteps
             << " vs " << factorSteps << ").\n";
    }
    else
    {
        cout << "  Here factorization needed fewer steps (" << factorSteps
             << " vs " << euclidSteps << "),\n";
        cout << "  because these numbers are small or have only small prime factors.\n";
    }
    cout << "  In general Euclid is faster: every step replaces a number by a\n";
    cout << "  remainder that is smaller than the divisor, so the numbers shrink\n";
    cout << "  very quickly. Factorization has to test many divisors (up to the\n";
    cout << "  square root) for EVERY number, which is slow for big primes.\n";
}

// Finds the GCD and/or LCM of the set in both ways and compares them.
void solveProblem(bool findGcd, bool findLcm)
{
    cout << "\nNumbers: ";
    printNumberList();
    cout << "\n";

    bool negative = false;
    for (int i = 0; i < numberCount; i++)
        if (numbers[i] < 0)
            negative = true;
    if (negative)
        cout << "(Negative numbers: their absolute values are used, the sign\n"
                " does not change which numbers divide them.)\n";

    if (allZero())
    {
        if (findGcd)
            cout << "All the numbers are 0: every integer divides 0, so the GCD is\n"
                    "NOT DEFINED (there is no greatest one).\n";
        if (findLcm)
            cout << "The LCM of numbers that contain 0 is 0.\n";
        return;
    }
    if (hasZero())
        cout << "(The set contains 0: gcd(0, n) = |n|, and the LCM is 0.)\n";

    // ---------- Way 1 ----------
    cout << "\n===== Way 1: Euclidean algorithm =====\n";
    int gcdSteps = 0;
    int lcmSteps = 0;
    long long gcd1 = 0;
    long long lcm1 = 0;
    bool lcm1TooBig = false;
    if (findGcd)
    {
        gcd1 = gcdOfSetEuclid(gcdSteps);
        cout << "  GCD = " << gcd1 << "   (" << gcdSteps << " mod steps)\n";
    }
    if (findLcm)
    {
        if (showSteps && findGcd)
            cout << "\n";
        lcm1 = lcmOfSetEuclid(lcmSteps, lcm1TooBig);
        cout << "  LCM = ";
        printValue(lcm1, lcm1TooBig);
        cout << "   (" << lcmSteps << " mod steps)\n";
    }
    int euclidSteps = gcdSteps + lcmSteps;

    // ---------- Way 2 ----------
    cout << "\n===== Way 2: Prime factorization =====\n";
    int factorSteps = factorizeAll();
    long long gcd2 = 0;
    long long lcm2 = 0;
    bool lcm2TooBig = false;
    if (findGcd)
    {
        gcd2 = gcdByFactorization();
        cout << "  GCD = " << gcd2 << "\n";
    }
    if (findLcm)
    {
        lcm2 = lcmByFactorization(lcm2TooBig);
        cout << "  LCM = ";
        printValue(lcm2, lcm2TooBig);
        cout << "\n";
    }
    cout << "  (" << factorSteps << " division tests to factorize the numbers)\n";

    // ---------- comparison ----------
    cout << "\n=============== COMPARISON ===============\n";
    printMethodLine("Euclid:        ", findGcd, findLcm, gcd1, lcm1, lcm1TooBig, euclidSteps);
    printMethodLine("Factorization: ", findGcd, findLcm, gcd2, lcm2, lcm2TooBig, factorSteps);

    bool match = true;
    if (findGcd && gcd1 != gcd2)
        match = false;
    if (findLcm && (lcm1 != lcm2 || lcm1TooBig != lcm2TooBig))
        match = false;
    if (match)
        cout << "\n  Both ways give the SAME answer.\n";
    else
        cout << "\n  WARNING: the two ways give different answers!\n";

    explainComparison(euclidSteps, factorSteps);
    cout << "==========================================\n";
}

// ======================================================================
//                     MODE 1: the assigned numbers
// ======================================================================
// !!! PLACEHOLDER - replace with the numbers from the sheet !!!

// Puts the assigned numbers into the set.
void loadAssignedNumbers()
{
    numberCount = 3;
    numbers[0] = 84;
    numbers[1] = 120;
    numbers[2] = 300;
}

// Solves the assigned problem with every step shown.
void runAssignedMode()
{
    cout << "\n--- Assigned numbers ---\n";
    loadAssignedNumbers();
    showSteps = true;
    solveProblem(true, true);   // assigned: GCD and LCM
}

// ======================================================================
//                     MODE 2: the user's own numbers
// ======================================================================

// Asks the user for their numbers step by step and solves the problem.
void runUserMode()
{
    cout << "\n--- Your own numbers ---\n";
    cout << "What do you want to find?\n";
    cout << "  1. GCD\n  2. LCM\n  3. Both\n";
    int choice = readNumber("Your choice: ", 1, 3);

    numberCount = readNumber("How many numbers (2 to 10)? ", 2, MAX_NUMBERS);
    for (int i = 0; i < numberCount && !inputClosed; i++)
    {
        numbers[i] = readNumber("  Number " + numberToText(i + 1) + ": ",
                                -MAX_VALUE, MAX_VALUE);
    }

    int stepsChoice = readNumber("Show every step? (1 = yes, 2 = no): ", 1, 2);
    if (inputClosed)
        return;
    showSteps = (stepsChoice == 1);

    solveProblem(choice == 1 || choice == 3, choice == 2 || choice == 3);
}

// ======================================================================
//                                main
// ======================================================================

// Shows the menu and runs the mode the user picks.
int main()
{
    cout << "=============================================\n";
    cout << "  Task 4: GCD and LCM - two ways compared\n";
    cout << "=============================================\n";

    while (!inputClosed)
    {
        cout << "\nMenu:\n";
        cout << "  1. Assigned numbers\n";
        cout << "  2. Enter my own numbers\n";
        cout << "  0. Exit\n";
        int choice = readNumber("Your choice: ", 0, 2);
        if (inputClosed)
            break;

        if (choice == 1)
            runAssignedMode();
        else if (choice == 2)
            runUserMode();
        else
            break;
    }

    cout << "\nGoodbye!\n";
    return 0;
}
