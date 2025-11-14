#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <vector>
#include <ctime>
#include <cstdlib>
#include <iomanip>
#include <limits> 
#include <cctype> 

// Include for file status checks (C++ standard method)
#include <cstdio> // For std::remove (used if file exists, not needed here but good to know)

using namespace std;

// --- Function Prototypes (Updated) ---
void displayMenu();
void encryptDecryptFile();
void checkPasswordStrength();
void generateRandomPassword();
bool processFile(const string& filename, const string& password, bool encrypt);
int getPasswordStrength(const string& password);
string generatePassword(int length);
bool checkAndCreateFile(const string& filename); // NEW: Helper to check/create file

// --- Simple XOR Encryption/Decryption Function (UNCHANGED) ---
bool processFile(const string& filename, const string& password, bool encrypt) {
    // ... (This function remains the same as the last version) ...
    // [The logic here is sound and doesn't need changes]

    // 1. Check if password is empty
    if (password.empty()) {
        cout << "\n? Error: Password cannot be empty." << endl;
        return false;
    }

    // 2. Open the input file
    ifstream inputFile(filename.c_str(), ios::binary);
    if (!inputFile.is_open()) {
        cout << "\n? Error: Could not open file '" << filename << "' for reading." << endl;
        return false;
    }

    // 3. Define the output file name
    string outputFilename;
    if (encrypt) {
        outputFilename = filename + ".enc";
    } else {
        if (filename.length() > 4 && filename.substr(filename.length() - 4) == ".enc") {
            outputFilename = filename.substr(0, filename.length() - 4) + ".dec";
        } else {
            cout << "\n?? Warning: Decryption on a file not ending in '.enc'. Outputting to '" << filename << ".dec'." << endl;
            outputFilename = filename + ".dec";
        }
    }
    
    // 4. Open the output file
    ofstream outputFile(outputFilename.c_str(), ios::binary);
    if (!outputFile.is_open()) {
        cout << "\n? Error: Could not open file '" << outputFilename << "' for writing." << endl;
        inputFile.close();
        return false;
    }

    char byte;
    long long passwordIndex = 0;
    
    // 5. Read byte by byte, apply XOR operation
    while (inputFile.get(byte)) {
        byte = byte ^ password[passwordIndex % password.length()];
        outputFile.put(byte);
        passwordIndex++;
    }

    // 6. Close files
    inputFile.close();
    outputFile.close();

    // 7. Success message
    if (encrypt) {
        cout << "\n? File *ENCRYPTED* successfully!" << endl;
        cout << "   - Original file: " << filename << endl;
        cout << "   - Encrypted file: " << outputFilename << endl;
        cout << "   - *NOTE:* The original file is still present. Delete it manually for security." << endl;
    } else {
        cout << "\n? File *DECRYPTED* successfully!" << endl;
        cout << "   - Encrypted file: " << filename << endl;
        cout << "   - Decrypted file: " << outputFilename << endl;
        cout << "   - The decrypted file has been saved with the '.dec' suffix." << endl;
    }
    
    return true;
}

// --- NEW HELPER FUNCTION: Check if a file exists and offer to create it ---
bool checkAndCreateFile(const string& filename) {
    ifstream file(filename.c_str());
    
    // Check if the file exists (file.good() is a quick check after construction)
    if (file.good()) {
        file.close();
        return true; // File exists, proceed with operation
    }
    
    file.close(); // Close the failed attempt

    // If we reach here, the file does NOT exist.
    cout << "\n?? File '" << filename << "' not found." << endl;
    cout << "   Do you want to create an empty text file now? (Y/N): ";
    char response;
    cin >> response;
    cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Clear buffer
    
    if (toupper(response) == 'Y') {
        // Attempt to create an empty file
        ofstream newFile(filename.c_str());
        if (newFile.is_open()) {
            newFile.close();
            cout << "   ? Empty file '" << filename << "' created successfully." << endl;
            return true;
        } else {
            cout << "   ? Error creating file '" << filename << "'. Check permissions." << endl;
            return false;
        }
    } else {
        cout << "   Operation cancelled by user." << endl;
        return false;
    }
}

// --- Main Encryption/Decryption Logic (MODIFIED) ---
void encryptDecryptFile() {
    cout << "\n--- File Lock/Unlock ---" << endl;
    cout << "Enter operation (E for Encrypt, D for Decrypt): ";
    char operation;
    cin >> operation;
    cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Clear buffer

    operation = toupper(operation);

    if (operation != 'E' && operation != 'D') {
        cout << "\n? Invalid operation. Please enter E or D." << endl;
        return;
    }

    string filename, password;
    cout << "Enter the file name (e.g., document.txt or document.txt.enc): ";
    getline(cin, filename);
    
    // --- NEW LOGIC HERE ---
    if (operation == 'E') {
        // For ENCRYPTION, check if the file exists. If not, offer to create it.
        if (!checkAndCreateFile(filename)) {
            // If creation was cancelled or failed, stop.
            return; 
        }
    } else { 
        // For DECRYPTION, the file MUST exist. If not, we stop.
        ifstream checkFile(filename.c_str());
        if (!checkFile.good()) {
            checkFile.close();
            cout << "\n? Error: Cannot find the file '" << filename << "' for decryption. Check the name." << endl;
            return;
        }
        checkFile.close();
    }
    // --- END NEW LOGIC ---

    cout << "Enter the password/key: ";
    getline(cin, password);

    // Call the core processing function
    if (operation == 'E') {
        processFile(filename, password, true);
    } else { // operation == 'D'
        processFile(filename, password, false);
    }
}

// --- Remaining Functions (UNCHANGED) ---

int getPasswordStrength(const string& password) {
    int score = 0;
    size_t length = password.length();

    // 1. Length Bonus
    if (length >= 8) score += 2;
    if (length >= 12) score += 3;

    // 2. Character Set Bonuses
    bool hasLower = false, hasUpper = false, hasDigit = false, hasSpecial = false;
    
    // FIX FOR C++98: Traditional index-based for loop
    for (size_t i = 0; i < length; ++i) {
        char c = password[i];
        if (islower(c)) hasLower = true;
        else if (isupper(c)) hasUpper = true;
        else if (isdigit(c)) hasDigit = true;
        else if (ispunct(c) || c == ' ') hasSpecial = true;
    }

    if (hasLower) score += 2;
    if (hasUpper) score += 2;
    if (hasDigit) score += 2;
    if (hasSpecial) score += 4;
    
    // 3. Diversity Bonus (requires 3 or more types)
    int charTypes = hasLower + hasUpper + hasDigit + hasSpecial;
    if (charTypes >= 3) score += 3;
    if (charTypes == 4) score += 4;

    return score;
}

void checkPasswordStrength() {
    cout << "\n--- Password Strength Checker ---" << endl;
    string password;
    cout << "Enter a password to check: ";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(cin, password);

    int score = getPasswordStrength(password);

    string strength_level;
    if (score < 5) strength_level = "?? Very Weak";
    else if (score < 8) strength_level = "?? Weak";
    else if (score < 12) strength_level = "?? Moderate";
    else if (score < 16) strength_level = "?? Strong";
    else strength_level = "?? Very Strong";

    cout << "------------------------------------------" << endl;
    cout << "Password: *" << password << "*" << endl;
    cout << "Strength Level: *" << strength_level << "* (Score: " << score << ")" << endl;
    cout << "------------------------------------------" << endl;
    cout << "Tips for Strong Passwords:" << endl;
    cout << " - Minimum 12 characters" << endl;
    cout << " - Mix of uppercase, lowercase, numbers, and symbols" << endl;
}

string generatePassword(int length) {
    const string CHARS = 
        "abcdefghijklmnopqrstuvwxyz"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "0123456789"
        "!@#$%^&*()-_+=<>?";

    string password = "";
    int chars_length = CHARS.length();

    if (length >= 4) {
        password += CHARS[rand() % 26]; // Lowercase
        password += CHARS[(rand() % 26) + 26]; // Uppercase
        password += CHARS[(rand() % 10) + 52]; // Digit
        password += CHARS[(rand() % (chars_length - 62)) + 62]; // Special
    }

    for (int i = password.length(); i < length; ++i) {
        password += CHARS[rand() % chars_length];
    }
    
    std::random_shuffle(password.begin(), password.end());

    return password;
}

void generateRandomPassword() {
    cout << "\n--- Random Password Generator ---" << endl;
    int length;
    cout << "Enter the desired password length (min 8, recommended 12+): ";
    if (!(cin >> length) || length < 8) {
        cin.clear(); 
        cin.ignore(numeric_limits<streamsize>::max(), '\n'); 
        cout << "\n? Invalid input or length too short. Defaulting to 12 characters." << endl;
        length = 12;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n'); 

    string generated = generatePassword(length);
    int score = getPasswordStrength(generated);
    
    string strength_level;
    if (score < 5) strength_level = "?? Very Weak";
    else if (score < 8) strength_level = "?? Weak";
    else if (score < 12) strength_level = "?? Moderate";
    else if (score < 16) strength_level = "?? Strong";
    else strength_level = "?? Very Strong";

    cout << "------------------------------------------" << endl;
    cout << "Suggested Password: *" << generated << "*" << endl;
    cout << "Strength Level: *" << strength_level << "*" << endl;
    cout << "------------------------------------------" << endl;
}

void displayMenu() {
    cout << "\n=======================================================" << endl;
    cout << "          Mini-Project: File Lock/Unlock Tool          " << endl;
    cout << "=======================================================" << endl;
    cout << "1. ?? Encrypt/Decrypt File (Lock/Unlock)" << endl;
    cout << "2. ?? Check Password Strength" << endl;
    cout << "3. ?? Suggest Random Password" << endl;
    cout << "4. ?? Exit" << endl;
    cout << "-------------------------------------------------------" << endl;
    cout << "Enter your choice (1-4): ";
}

int main() {
    srand(time(0));

    int choice;
    do {
        displayMenu();
        if (!(cin >> choice)) {
            cin.clear(); 
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); 
            choice = 0; 
        }

        switch (choice) {
            case 1:
                encryptDecryptFile();
                break;
            case 2:
                checkPasswordStrength();
                break;
            case 3:
                generateRandomPassword();
                break;
            case 4:
                cout << "\n?? Exiting the program. Thank you!" << endl;
                break;
            default:
                cout << "\n? Invalid choice. Please enter a number between 1 and 4." << endl;
                break;
        }
    } while (choice != 4);

    return 0;
}