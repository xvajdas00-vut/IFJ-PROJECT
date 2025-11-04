/**
 * @file test_scanner.c
 * @brief Blackbox testy pre lexikálny analyzátor IFJ25
 * @author !!! ChatGPT !!!
 * 
 * Testuje scanner.c a scanner.h zo zložky src/
 * Používa blackbox prístup - testuje len verejné rozhranie
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "../src/scanner.h"

// Farby pre výstup
#define COLOR_GREEN "\033[0;32m"
#define COLOR_RED "\033[0;31m"
#define COLOR_YELLOW "\033[0;33m"
#define COLOR_BLUE "\033[0;34m"
#define COLOR_RESET "\033[0m"

// Počítadlá testov
static int ifjTestsPassed = 0;
static int ifjTestsFailed = 0;
static int ifjTestsTotal = 0;

/**
 * @brief Vytvorí dočasný súbor s daným obsahom
 * 
 * @param ifjContent Obsah súboru
 * @return FILE* Pointer na otvorený súbor
 */
FILE* ifjCreateTempFile(const char* ifjContent)
{
    FILE* ifjFile = tmpfile();
    if (!ifjFile) {
        fprintf(stderr, "Chyba: Nepodarilo sa vytvoriť dočasný súbor\n");
        return NULL;
    }
    fprintf(ifjFile, "%s", ifjContent);
    rewind(ifjFile);
    return ifjFile;
}

/**
 * @brief Vráti názov typu tokenu
 * 
 * @param ifjType Typ tokenu
 * @return const char* Názov typu
 */
const char* ifjTokenTypeName(TokenType ifjType)
{
    switch (ifjType) {
        // Keywords
        case KW_CLASS: return "KW_CLASS";
        case KW_IF: return "KW_IF";
        case KW_ELSE: return "KW_ELSE";
        case KW_IS: return "KW_IS";
        case KW_VAL_NULL: return "KW_VAL_NULL";
        case KW_RETURN: return "KW_RETURN";
        case KW_VAR: return "KW_VAR";
        case KW_WHILE: return "KW_WHILE";
        case KW_IFJ: return "KW_IFJ";
        case KW_STATIC: return "KW_STATIC";
        case KW_IMPORT: return "KW_IMPORT";
        case KW_FOR: return "KW_FOR";
        case KW_TYPE_NUM: return "KW_TYPE_NUM";
        case KW_TYPE_STRING: return "KW_TYPE_STRING";
        case KW_TYPE_NULL: return "KW_TYPE_NULL";
        case KW_TYPE_BOOL: return "KW_TYPE_BOOL";
        
        // Symbols
        case LPAR: return "LPAR";
        case RPAR: return "RPAR";
        case LCURLY: return "LCURLY";
        case RCURLY: return "RCURLY";
        case COMMA: return "COMMA";
        case ASSIGN: return "ASSIGN";
        case DOT: return "DOT";
        case EOL: return "EOL";
        case EOF_TOKEN: return "EOF_TOKEN";
        
        // Operators
        case PLUS: return "PLUS";
        case MINUS: return "MINUS";
        case MULTIPLY: return "MULTIPLY";
        case DIVIDE: return "DIVIDE";
        case IS_SMALLER: return "IS_SMALLER";
        case IS_BIGGER: return "IS_BIGGER";
        case IS_SMALLER_OR_EQUAL: return "IS_SMALLER_OR_EQUAL";
        case IS_BIGGER_OR_EQUAL: return "IS_BIGGER_OR_EQUAL";
        case IS_EQUAL: return "IS_EQUAL";
        case IS_NOT_EQUAL: return "IS_NOT_EQUAL";
        
        // Literals / Identifiers
        case IDENTIFIER: return "IDENTIFIER";
        case GLOBAL_IDENTIFIER: return "GLOBAL_IDENTIFIER";
        case INT_LITERAL: return "INT_LITERAL";
        case FLOAT_LITERAL: return "FLOAT_LITERAL";
        case STRING_LITERAL: return "STRING_LITERAL";
        case MULTILINE_STRING_LITERAL: return "MULTILINE_STRING_LITERAL";
        
        // Error
        case TOKEN_ERROR: return "TOKEN_ERROR";
        
        default: return "UNKNOWN";
    }
}

/**
 * @brief Inicializuje scanner
 * 
 * @param ifjScanner Scanner na inicializáciu
 * @param ifjFile Vstupný súbor
 */
void ifjInitScanner(Scanner* ifjScanner, FILE* ifjFile)
{
    ifjScanner->source = ifjFile;
    ifjScanner->line = 1;
    ifjScanner->prologueRead = false;
    ifjScanner->firstRead = false;
}

/**
 * @brief Uvoľní token
 * 
 * @param ifjToken Token na uvoľnenie
 */
void ifjFreeToken(Token* ifjToken)
{
    if (ifjToken && ifjToken->value) {
        // Uvoľni stringVal len ak existuje a len pre typy, ktoré ho používajú
        if ((ifjToken->type == IDENTIFIER || 
             ifjToken->type == GLOBAL_IDENTIFIER ||
             ifjToken->type == STRING_LITERAL ||
             ifjToken->type == MULTILINE_STRING_LITERAL ||
             ifjToken->type >= KW_CLASS) &&  // Keywords
            ifjToken->value->stringVal) {
            free(ifjToken->value->stringVal);
            ifjToken->value->stringVal = NULL;
        }
        free(ifjToken->value);
        ifjToken->value = NULL;
    }
}

/**
 * @brief Vykoná jeden test
 * 
 * @param ifjTestName Názov testu
 * @param ifjInput Vstupný reťazec
 * @param ifjExpectedType Očakávaný typ tokenu
 * @param ifjExpectedStr Očakávaná hodnota reťazca (NULL = nekontroluje sa)
 */
void ifjRunTest(const char* ifjTestName, const char* ifjInput, 
                TokenType ifjExpectedType, const char* ifjExpectedStr)
{
    ifjTestsTotal++;
    
    FILE* ifjFile = ifjCreateTempFile(ifjInput);
    if (!ifjFile) {
        ifjTestsFailed++;
        return;
    }
    
    Scanner ifjScanner;
    ifjInitScanner(&ifjScanner, ifjFile);
    
    Token ifjToken;
    int ifjResult = getNextToken(&ifjScanner, &ifjToken);
    
    int ifjPassed = 1;
    
    // Kontrola chyby vs úspech
    if ((ifjExpectedType == TOKEN_ERROR && ifjResult == 0) ||
        (ifjExpectedType != TOKEN_ERROR && ifjResult != 0)) {
        printf("%s[FAIL]%s %s\n", COLOR_RED, COLOR_RESET, ifjTestName);
        printf("  Očakávaný výsledok: %s, Získaný: %s\n",
               ifjExpectedType == TOKEN_ERROR ? "chyba" : "úspech",
               ifjResult != 0 ? "chyba" : "úspech");
        ifjPassed = 0;
    }
    
    // Kontrola typu tokenu
    if (ifjPassed && ifjToken.type != ifjExpectedType) {
        printf("%s[FAIL]%s %s\n", COLOR_RED, COLOR_RESET, ifjTestName);
        printf("  Očakávaný typ: %s, Získaný: %s\n", 
               ifjTokenTypeName(ifjExpectedType), 
               ifjTokenTypeName(ifjToken.type));
        ifjPassed = 0;
    }
    
    // Kontrola reťazcovej hodnoty
    if (ifjPassed && ifjExpectedStr != NULL) {
        if (ifjToken.value == NULL || ifjToken.value->stringVal == NULL) {
            printf("%s[FAIL]%s %s\n", COLOR_RED, COLOR_RESET, ifjTestName);
            printf("  Očakávaná hodnota: '%s', Získaná: NULL\n", ifjExpectedStr);
            ifjPassed = 0;
        } else if (strcmp(ifjToken.value->stringVal, ifjExpectedStr) != 0) {
            printf("%s[FAIL]%s %s\n", COLOR_RED, COLOR_RESET, ifjTestName);
            printf("  Očakávaná hodnota: '%s', Získaná: '%s'\n", 
                   ifjExpectedStr, ifjToken.value->stringVal);
            ifjPassed = 0;
        }
    }
    
    if (ifjPassed) {
        printf("%s[PASS]%s %s\n", COLOR_GREEN, COLOR_RESET, ifjTestName);
        ifjTestsPassed++;
    } else {
        ifjTestsFailed++;
    }
    
    ifjFreeToken(&ifjToken);
    fclose(ifjFile);
}

/**
 * @brief Testuje chybový stav
 */
void ifjRunErrorTest(const char* ifjTestName, const char* ifjInput)
{
    ifjRunTest(ifjTestName, ifjInput, TOKEN_ERROR, NULL);
}

/**
 * @brief Testy identifikátorov
 */
void ifjTestIdentifiers(void)
{
    printf("\n%s=== Testy identifikátorov ===%s\n", COLOR_YELLOW, COLOR_RESET);
    
    // Lokálne premenné - musia začínať písmenom
    ifjRunTest("Jednoduchý identifikátor", "variable", 
               IDENTIFIER, "variable");
    ifjRunTest("Identifikátor s číslom", "var123", 
               IDENTIFIER, "var123");
    ifjRunTest("Identifikátor s podčiarkovníkom", "my_var", 
               IDENTIFIER, "my_var");
    ifjRunTest("Komplexný identifikátor", "x_1_Test", 
               IDENTIFIER, "x_1_Test");
    
    // Globálne premenné - začínajú __
    ifjRunTest("Globálna premenná", "__global", 
               GLOBAL_IDENTIFIER, "__global");
    ifjRunTest("Globálna premenná s číslom", "__var123", 
               GLOBAL_IDENTIFIER, "__var123");
    ifjRunTest("Globálna premenná komplex", "__my_Global_2", 
               GLOBAL_IDENTIFIER, "__my_Global_2");
    
    // Chybové prípady
    ifjRunErrorTest("Identifikátor začínajúci číslom", "123var");
}

/**
 * @brief Testy kľúčových slov
 */
void ifjTestKeywords(void)
{
    printf("\n%s=== Testy kľúčových slov ===%s\n", COLOR_YELLOW, COLOR_RESET);
    
    const struct {
        const char* ifjKeyword;
        TokenType ifjType;
    } ifjKeywords[] = {
        {"class", KW_CLASS},
        {"if", KW_IF},
        {"else", KW_ELSE},
        {"is", KW_IS},
        {"null", KW_VAL_NULL},
        {"return", KW_RETURN},
        {"var", KW_VAR},
        {"while", KW_WHILE},
        {"Ifj", KW_IFJ},
        {"static", KW_STATIC},
        {"import", KW_IMPORT},
        {"for", KW_FOR},
        {"Num", KW_TYPE_NUM},
        {"String", KW_TYPE_STRING},
        {"Null", KW_TYPE_NULL},
        {"Bool", KW_TYPE_BOOL},
    };
    
    for (size_t i = 0; i < sizeof(ifjKeywords) / sizeof(ifjKeywords[0]); i++) {
        char ifjTestName[100];
        snprintf(ifjTestName, sizeof(ifjTestName), 
                 "Kľúčové slovo: %s", ifjKeywords[i].ifjKeyword);
        ifjRunTest(ifjTestName, ifjKeywords[i].ifjKeyword, 
                   ifjKeywords[i].ifjType, ifjKeywords[i].ifjKeyword);
    }
    
    // Case-sensitive testy
    ifjRunTest("Nie kľúčové - CLASS", "CLASS", 
               IDENTIFIER, "CLASS");
    ifjRunTest("Nie kľúčové - While", "While", 
               IDENTIFIER, "While");
}

/**
 * @brief Testy číselných literálov
 */
void ifjTestNumbers(void)
{
    printf("\n%s=== Testy číselných literálov ===%s\n", 
           COLOR_YELLOW, COLOR_RESET);
    
    // Celočíselné
    ifjRunTest("Int - nula", "0", INT_LITERAL, NULL);
    ifjRunTest("Int - jednoduchý", "123", INT_LITERAL, NULL);
    ifjRunTest("Int - veľký", "999999999", INT_LITERAL, NULL);
    
    // Hexadecimálne
    ifjRunTest("Hex - malé", "0xff", INT_LITERAL, NULL);
    ifjRunTest("Hex - veľké", "0xFF", INT_LITERAL, NULL);
    ifjRunTest("Hex - mix", "0x1A2b", INT_LITERAL, NULL);
    
    // Desatinné
    ifjRunTest("Float - jednoduchý", "3.14", FLOAT_LITERAL, NULL);
    ifjRunTest("Float - s nulami", "0.001", FLOAT_LITERAL, NULL);
    
    // S exponentom
    ifjRunTest("Float - exp e", "1e10", FLOAT_LITERAL, NULL);
    ifjRunTest("Float - exp E", "1E10", FLOAT_LITERAL, NULL);
    ifjRunTest("Float - exp +", "1e+5", FLOAT_LITERAL, NULL);
    ifjRunTest("Float - exp -", "1e-5", FLOAT_LITERAL, NULL);
    
    // Kombinácie
    ifjRunTest("Float - des + exp", "3.14e10", FLOAT_LITERAL, NULL);
    ifjRunTest("Float - komplex", "123.456e-78", FLOAT_LITERAL, NULL);
}

/**
 * @brief Testy reťazcových literálov
 */
void ifjTestStrings(void)
{
    printf("\n%s=== Testy reťazcových literálov ===%s\n", 
           COLOR_YELLOW, COLOR_RESET);
    
    // Jednoduché reťazce
    ifjRunTest("String - prázdny", "\"\"", 
               STRING_LITERAL, "");
    ifjRunTest("String - jednoduchý", "\"hello\"", 
               STRING_LITERAL, "hello");
    ifjRunTest("String - s medzerami", "\"hello world\"", 
               STRING_LITERAL, "hello world");
    
    // Escape sekvence
    ifjRunTest("String - \\n", "\"line1\\nline2\"", 
               STRING_LITERAL, "line1\nline2");
    ifjRunTest("String - \\t", "\"tab\\there\"", 
               STRING_LITERAL, "tab\there");
    ifjRunTest("String - \\\"", "\"say \\\"hi\\\"\"", 
               STRING_LITERAL, "say \"hi\"");
    ifjRunTest("String - \\\\", "\"back\\\\slash\"", 
               STRING_LITERAL, "back\\slash");
    ifjRunTest("String - \\0", "\"null\\0byte\"", 
               STRING_LITERAL, "null\0byte");
    
    // Hex escape
    ifjRunTest("String - \\x41", "\"\\x41\"", 
               STRING_LITERAL, "A");
    ifjRunTest("String - \\x20", "\"hello\\x20world\"", 
               STRING_LITERAL, "hello world");
    
    // Víceřádkové
    ifjRunTest("Multistring - jednoduchý", "\"\"\"hello\"\"\"", 
               MULTILINE_STRING_LITERAL, "hello");
    
    // Chybové
    ifjRunErrorTest("String - neukončený", "\"hello");
    ifjRunErrorTest("String - newline", "\"hello\nworld\"");
    ifjRunErrorTest("String - neplatný escape", "\"\\q\"");
}

/**
 * @brief Testy operátorov
 */
void ifjTestOperators(void)
{
    printf("\n%s=== Testy operátorov ===%s\n", COLOR_YELLOW, COLOR_RESET);
    
    ifjRunTest("Operátor +", "+", PLUS, NULL);
    ifjRunTest("Operátor -", "-", MINUS, NULL);
    ifjRunTest("Operátor *", "*", MULTIPLY, NULL);
    ifjRunTest("Operátor /", "/", DIVIDE, NULL);
    
    ifjRunTest("Operátor <", "<", IS_SMALLER, NULL);
    ifjRunTest("Operátor >", ">", IS_BIGGER, NULL);
    ifjRunTest("Operátor <=", "<=", IS_SMALLER_OR_EQUAL, NULL);
    ifjRunTest("Operátor >=", ">=", IS_BIGGER_OR_EQUAL, NULL);
    ifjRunTest("Operátor ==", "==", IS_EQUAL, NULL);
    ifjRunTest("Operátor !=", "!=", IS_NOT_EQUAL, NULL);
    ifjRunTest("Operátor =", "=", ASSIGN, NULL);
    
    ifjRunTest("Zátvorka (", "(", LPAR, NULL);
    ifjRunTest("Zátvorka )", ")", RPAR, NULL);
    ifjRunTest("Zložená {", "{", LCURLY, NULL);
    ifjRunTest("Zložená }", "}", RCURLY, NULL);
    ifjRunTest("Čiarka", ",", COMMA, NULL);
    ifjRunTest("Bodka", ".", DOT, NULL);
}

/**
 * @brief Testy komentárov
 */
void ifjTestComments(void)
{
    printf("\n%s=== Testy komentárov ===%s\n", COLOR_YELLOW, COLOR_RESET);
    
    // Riadkové komentáre - scanner vracia EOL
    ifjRunTest("Riadkový komentár", "// toto je komentar\n", EOL, NULL);
    
    // Blokové komentáre - preskočia sa
    FILE* ifjFile = ifjCreateTempFile("/* komentar */123");
    Scanner ifjScanner;
    ifjInitScanner(&ifjScanner, ifjFile);
    Token ifjToken;
    
    int ifjResult = getNextToken(&ifjScanner, &ifjToken);
    int ifjPassed = (ifjResult == 0 && ifjToken.type == INT_LITERAL);
    
    printf("%s[%s]%s Blokový komentár\n", 
           ifjPassed ? COLOR_GREEN : COLOR_RED,
           ifjPassed ? "PASS" : "FAIL",
           COLOR_RESET);
    
    if (ifjPassed) ifjTestsPassed++; else ifjTestsFailed++;
    ifjTestsTotal++;
    
    ifjFreeToken(&ifjToken);
    fclose(ifjFile);
    
    // Vnorený blokový komentár
    ifjFile = ifjCreateTempFile("/* outer /* inner */ outer */var");
    ifjInitScanner(&ifjScanner, ifjFile);
    
    ifjResult = getNextToken(&ifjScanner, &ifjToken);
    ifjPassed = (ifjResult == 0 && ifjToken.type == KW_VAR);
    
    printf("%s[%s]%s Vnorený blokový komentár\n", 
           ifjPassed ? COLOR_GREEN : COLOR_RED,
           ifjPassed ? "PASS" : "FAIL",
           COLOR_RESET);
    
    if (ifjPassed) ifjTestsPassed++; else ifjTestsFailed++;
    ifjTestsTotal++;
    
    ifjFreeToken(&ifjToken);
    fclose(ifjFile);
    
    // Neukončený blokový komentár
    ifjRunErrorTest("Neukončený blokový komentár", "/* komentar");
}

/**
 * @brief Testy EOL a EOF
 */
void ifjTestSpecialTokens(void)
{
    printf("\n%s=== Testy špeciálnych tokenov ===%s\n", 
           COLOR_YELLOW, COLOR_RESET);
    
    ifjRunTest("Nový riadok", "\n", EOL, NULL);
    ifjRunTest("EOF", "", EOF_TOKEN, NULL);
    
    // Viacero prázdnych riadkov
    FILE* ifjFile = ifjCreateTempFile("\n\n\nvar");
    Scanner ifjScanner;
    ifjInitScanner(&ifjScanner, ifjFile);
    
    Token ifjToken1, ifjToken2;
    getNextToken(&ifjScanner, &ifjToken1);
    getNextToken(&ifjScanner, &ifjToken2);
    
    int ifjPassed = (ifjToken1.type == EOL && ifjToken2.type == KW_VAR);
    
    printf("%s[%s]%s Viacero EOL\n", 
           ifjPassed ? COLOR_GREEN : COLOR_RED,
           ifjPassed ? "PASS" : "FAIL",
           COLOR_RESET);
    
    if (ifjPassed) ifjTestsPassed++; else ifjTestsFailed++;
    ifjTestsTotal++;
    
    ifjFreeToken(&ifjToken1);
    ifjFreeToken(&ifjToken2);
    fclose(ifjFile);
}

/**
 * @brief Testy sekvencií tokenov
 */
void ifjTestSequences(void)
{
    printf("\n%s=== Testy sekvencií tokenov ===%s\n", 
           COLOR_YELLOW, COLOR_RESET);
    
    // Test: var x = 123
    FILE* ifjFile = ifjCreateTempFile("var x = 123");
    Scanner ifjScanner;
    ifjInitScanner(&ifjScanner, ifjFile);
    
    Token ifjTokens[4];
    for (int i = 0; i < 4; i++) {
        getNextToken(&ifjScanner, &ifjTokens[i]);
    }
    
    int ifjPassed = (ifjTokens[0].type == KW_VAR &&
                     ifjTokens[1].type == IDENTIFIER &&
                     ifjTokens[2].type == ASSIGN &&
                     ifjTokens[3].type == INT_LITERAL);
    
    printf("%s[%s]%s Sekvencia: var x = 123\n", 
           ifjPassed ? COLOR_GREEN : COLOR_RED,
           ifjPassed ? "PASS" : "FAIL",
           COLOR_RESET);
    
    if (ifjPassed) ifjTestsPassed++; else ifjTestsFailed++;
    ifjTestsTotal++;
    
    for (int i = 0; i < 4; i++) {
        ifjFreeToken(&ifjTokens[i]);
    }
    fclose(ifjFile);
    
    // Test: Ifj.write
    ifjFile = ifjCreateTempFile("Ifj.write");
    ifjInitScanner(&ifjScanner, ifjFile);
    
    Token ifjToken1, ifjToken2, ifjToken3;
    getNextToken(&ifjScanner, &ifjToken1);
    getNextToken(&ifjScanner, &ifjToken2);
    getNextToken(&ifjScanner, &ifjToken3);
    
    ifjPassed = (ifjToken1.type == KW_IFJ &&
                 ifjToken2.type == DOT &&
                 ifjToken3.type == IDENTIFIER &&
                 strcmp(ifjToken3.value->stringVal, "write") == 0);
    
    printf("%s[%s]%s Vestavená funkcia: Ifj.write\n", 
           ifjPassed ? COLOR_GREEN : COLOR_RED,
           ifjPassed ? "PASS" : "FAIL",
           COLOR_RESET);
    
    if (ifjPassed) ifjTestsPassed++; else ifjTestsFailed++;
    ifjTestsTotal++;
    
    ifjFreeToken(&ifjToken1);
    ifjFreeToken(&ifjToken2);
    ifjFreeToken(&ifjToken3);
    fclose(ifjFile);
}

/**
 * @brief Test prologu
 */
void ifjTestPrologue(void)
{
    printf("\n%s=== Test prologu ===%s\n", COLOR_YELLOW, COLOR_RESET);
    
    // Správny prolog
    FILE* ifjFile = ifjCreateTempFile("import \"ifj25\" for Ifj");
    Scanner ifjScanner;
    ifjInitScanner(&ifjScanner, ifjFile);
    
    int ifjResult = readPrologue(&ifjScanner);
    int ifjPassed = (ifjResult == 0 && ifjScanner.prologueRead);
    
    printf("%s[%s]%s Správny prolog\n", 
           ifjPassed ? COLOR_GREEN : COLOR_RED,
           ifjPassed ? "PASS" : "FAIL",
           COLOR_RESET);
    
    if (ifjPassed) ifjTestsPassed++; else ifjTestsFailed++;
    ifjTestsTotal++;
    
    fclose(ifjFile);
    
    // Nesprávny prolog
    ifjFile = ifjCreateTempFile("import \"wrong\" for Ifj");
    ifjInitScanner(&ifjScanner, ifjFile);
    
    ifjResult = readPrologue(&ifjScanner);
    ifjPassed = (ifjResult != 0);
    
    printf("%s[%s]%s Nesprávny prolog\n", 
           ifjPassed ? COLOR_GREEN : COLOR_RED,
           ifjPassed ? "PASS" : "FAIL",
           COLOR_RESET);
    
    if (ifjPassed) ifjTestsPassed++; else ifjTestsFailed++;
    ifjTestsTotal++;
    
    fclose(ifjFile);
}

/**
 * @brief Hlavná funkcia testov
 */
int main(void)
{
    printf("\n");
    printf("╔════════════════════════════════════════════════╗\n");
    printf("║   BLACKBOX TESTY LEXIKÁLNEHO ANALYZÁTORA       ║\n");
    printf("║              IFJ25 Project                     ║\n");
    printf("╚════════════════════════════════════════════════╝\n");
    
    ifjTestIdentifiers();
    ifjTestKeywords();
    ifjTestNumbers();
    ifjTestStrings();
    ifjTestOperators();
    ifjTestComments();
    ifjTestSpecialTokens();
    ifjTestSequences();
    ifjTestPrologue();
    
    // Sumarizácia
    printf("\n");
    printf("╔════════════════════════════════════════════════╗\n");
    printf("║              VÝSLEDKY TESTOV                   ║\n");
    printf("╠════════════════════════════════════════════════╣\n");
    printf("║  Celkovo testov:    %s%-4d%s                      ║\n", 
           COLOR_YELLOW, ifjTestsTotal, COLOR_RESET);
    printf("║  Úspešných:         %s%-4d%s                      ║\n", 
           COLOR_GREEN, ifjTestsPassed, COLOR_RESET);
    printf("║  Neúspešných:       %s%-4d%s                      ║\n", 
           COLOR_RED, ifjTestsFailed, COLOR_RESET);
    
    if (ifjTestsFailed == 0) {
        printf("╠════════════════════════════════════════════════╣\n");
        printf("║  %s✓ VŠETKY TESTY PREŠLI!%s                       ║\n", 
               COLOR_GREEN, COLOR_RESET);
    }
    printf("╚════════════════════════════════════════════════╝\n");
    printf("\n");
    
    return (ifjTestsFailed == 0) ? 0 : 1;
}