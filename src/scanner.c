/**
 * @file scanner.c
 * @author Samuel Vajda (xvajdas00)
 * @brief Scanner (lexical analyzer) implementation for IFJ25 compiler
 */

#include "scanner.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

// ==================== HELPER FUNCTIONS ====================

/**
 * @brief Check if character is whitespace (excluding newline)
 * @param ifjChar Character to check
 * @return true if whitespace (space or tab), false otherwise
 */
static bool ifjIsWhitespace(int ifjChar)
{
    return ifjChar == ' ' || ifjChar == '\t';
}

/**
 * @brief Check if character can start an identifier
 * @param ifjChar Character to check
 * @return true if letter or underscore, false otherwise
 */
static bool ifjIsIdentifierStart(int ifjChar)
{
    return isalpha(ifjChar) || ifjChar == '_';
}

/**
 * @brief Check if character can be part of identifier
 * @param ifjChar Character to check
 * @return true if alphanumeric or underscore, false otherwise
 */
static bool ifjIsIdentifierPart(int ifjChar)
{
    return isalnum(ifjChar) || ifjChar == '_';
}

/**
 * @brief Allocate and initialize token value
 * @return Pointer to allocated TokenValue or NULL on error
 */
static TokenValue *ifjAllocTokenValue(void)
{
    TokenValue *ifjVal = (TokenValue *)malloc(sizeof(TokenValue));
    if (ifjVal)
    {
        ifjVal->stringVal = NULL;
        ifjVal->intVal = 0;
        ifjVal->floatVal = 0.0;
    }
    return ifjVal;
}

/**
 * @brief Convert hex digit character to integer value
 * @param ifjHexChar Hex digit character
 * @return Integer value 0-15, or -1 on error
 */
static int ifjHexToInt(int ifjHexChar)
{
    if (ifjHexChar >= '0' && ifjHexChar <= '9') return ifjHexChar - '0';
    if (ifjHexChar >= 'a' && ifjHexChar <= 'f') return ifjHexChar - 'a' + 10;
    if (ifjHexChar >= 'A' && ifjHexChar <= 'F') return ifjHexChar - 'A' + 10;
    return -1;
}

// ==================== SCANNER INIT/DISPOSE ====================

void initScanner(Scanner *ifjScanner, FILE *ifjSource)
{
    ifjScanner->source = ifjSource;
    ifjScanner->line = 1;
    ifjScanner->prologueRead = false;
    ifjScanner->isLookingAhead = false;
    ifjScanner->lastWasEOL = false;
    memset(&ifjScanner->LookAheadToken, 0, sizeof(Token));
}

void disposeScanner(Scanner *ifjScanner)
{
    if (ifjScanner->isLookingAhead)
    {
        freeToken(&ifjScanner->LookAheadToken);
    }
}

void freeToken(Token *ifjToken)
{
    if (ifjToken->value)
    {
        if (ifjToken->value->stringVal)
        {
            free(ifjToken->value->stringVal);
        }
        free(ifjToken->value);
        ifjToken->value = NULL;
    }
}


// ==================== KEYWORD IDENTIFICATION ====================

TokenType identifyKeyword(const char *ifjStr)
{
    static const struct
    {
        const char *ifjKeyword;
        TokenType ifjType;
    } ifjKeywords[] = {{"class", KW_CLASS},    {"if", KW_IF},
                       {"else", KW_ELSE},      {"is", KW_IS},
                       {"null", KW_VAL_NULL},  {"return", KW_RETURN},
                       {"var", KW_VAR},        {"while", KW_WHILE},
                       {"Ifj", KW_IFJ},        {"static", KW_STATIC},
                       {"import", KW_IMPORT},  {"for", KW_FOR},
                       {"Num", KW_TYPE_NUM},   {"String", KW_TYPE_STRING},
                       {"Null", KW_TYPE_NULL}, {"Bool", KW_TYPE_BOOL},
                       {"true", KW_VAL_TRUE},  {"false", KW_VAL_FALSE},
                       {NULL, IDENTIFIER}};

    for (int ifjIdx = 0; ifjKeywords[ifjIdx].ifjKeyword != NULL; ifjIdx++)
    {
        if (strcmp(ifjStr, ifjKeywords[ifjIdx].ifjKeyword) == 0)
        {
            return ifjKeywords[ifjIdx].ifjType;
        }
    }
    return IDENTIFIER;
}

// ==================== STRING PROCESSING ====================

/**
 * @brief Process escape sequence in string literal
 * @param ifjScanner Scanner state
 * @param ifjBuffer String buffer
 * @param ifjCapacity Current buffer capacity
 * @param ifjLength Current string length
 * @return 0 on success, 1 on error
 */
static int ifjProcessEscape(Scanner *ifjScanner, char **ifjBuffer, size_t *ifjCapacity,
                            size_t *ifjLength)
{
    int ifjChar = fgetc(ifjScanner->source);
    char ifjEscaped = 0;

    switch (ifjChar)
    {
        case '"':
            ifjEscaped = '"';
            break;
        case 'n':
            ifjEscaped = '\n';
            break;
        case 'r':
            ifjEscaped = '\r';
            break;
        case 't':
            ifjEscaped = '\t';
            break;
        case '\\':
            ifjEscaped = '\\';
            break;
        case '0':
            ifjEscaped = '\0';
            break;
        case 'x':
        {
            // Hex escape sequence \xdd
            int ifjHex1 = fgetc(ifjScanner->source);
            int ifjHex2 = fgetc(ifjScanner->source);

            int ifjVal1 = ifjHexToInt(ifjHex1);
            int ifjVal2 = ifjHexToInt(ifjHex2);

            if (ifjVal1 == -1 || ifjVal2 == -1) return 1;

            ifjEscaped = (char)(ifjVal1 * 16 + ifjVal2);
            break;
        }
        default:
            return 1;
    }

    // Ensure buffer capacity
    if (*ifjLength >= *ifjCapacity - 1)
    {
        *ifjCapacity *= 2;
        char *ifjNewBuf = (char *)realloc(*ifjBuffer, *ifjCapacity);
        if (!ifjNewBuf) return 1;
        *ifjBuffer = ifjNewBuf;
    }

    (*ifjBuffer)[(*ifjLength)++] = ifjEscaped;
    return 0;
}

/**
 * @brief Read string literal
 * @param ifjScanner Scanner state
 * @param ifjToken Token to fill
 * @return 0 on success, 1 on error
 */
static int ifjReadString(Scanner *ifjScanner, Token *ifjToken)
{
    size_t ifjCapacity = 32;
    size_t ifjLength = 0;
    char *ifjBuffer = (char *)malloc(ifjCapacity);
    if (!ifjBuffer) return 1;

    int ifjChar;
    while ((ifjChar = fgetc(ifjScanner->source)) != EOF)
    {
        if (ifjChar == '"')
        {
            // End of string
            ifjBuffer[ifjLength] = '\0';
            ifjToken->type = STRING_LITERAL;
            ifjToken->value = ifjAllocTokenValue();
            if (!ifjToken->value)
            {
                free(ifjBuffer);
                return 1;
            }
            ifjToken->value->stringVal = ifjBuffer;
            return 0;
        }
        else if (ifjChar == '\n')
        {
            // Newline not allowed in regular string
            free(ifjBuffer);
            return 1;
        }
        else if (ifjChar == '\\')
        {
            // Escape sequence
            if (ifjProcessEscape(ifjScanner, &ifjBuffer, &ifjCapacity, &ifjLength) != 0)
            {
                free(ifjBuffer);
                return 1;
            }
        }
        else
        {
            // Regular character
            if (ifjLength >= ifjCapacity - 1)
            {
                ifjCapacity *= 2;
                char *ifjNewBuf = (char *)realloc(ifjBuffer, ifjCapacity);
                if (!ifjNewBuf)
                {
                    free(ifjBuffer);
                    return 1;
                }
                ifjBuffer = ifjNewBuf;
            }
            ifjBuffer[ifjLength++] = (char)ifjChar;
        }
    }

    free(ifjBuffer);
    return 1;  // EOF before closing quote
}

/**
 * @brief Read multiline string literal (""")
 * @param ifjScanner Scanner state
 * @param ifjToken Token to fill
 * @return 0 on success, 1 on error
 */
static int ifjReadMultilineString(Scanner *ifjScanner, Token *ifjToken)
{
    size_t ifjCapacity = 64;
    size_t ifjLength = 0;
    char *ifjBuffer = (char *)malloc(ifjCapacity);
    if (!ifjBuffer) return 1;

    bool ifjFirstLine = true;
    int ifjChar;

    while ((ifjChar = fgetc(ifjScanner->source)) != EOF)
    {
        if (ifjChar == '"')
        {
            // Check for closing """
            int ifjNext1 = fgetc(ifjScanner->source);
            if (ifjNext1 == '"')
            {
                int ifjNext2 = fgetc(ifjScanner->source);
                if (ifjNext2 == '"')
                {
                    // Found closing """
                    ifjBuffer[ifjLength] = '\0';
                    ifjToken->type = MULTILINE_STRING_LITERAL;
                    ifjToken->value = ifjAllocTokenValue();
                    if (!ifjToken->value)
                    {
                        free(ifjBuffer);
                        return 1;
                    }
                    ifjToken->value->stringVal = ifjBuffer;
                    return 0;
                }
                else
                {
                    // Not closing, store the quotes
                    if (ifjLength + 2 >= ifjCapacity)
                    {
                        ifjCapacity *= 2;
                        char *ifjNewBuf = (char *)realloc(ifjBuffer, ifjCapacity);
                        if (!ifjNewBuf)
                        {
                            free(ifjBuffer);
                            return 1;
                        }
                        ifjBuffer = ifjNewBuf;
                    }
                    ifjBuffer[ifjLength++] = '"';
                    ifjBuffer[ifjLength++] = (char)ifjNext1;
                    ungetc(ifjNext2, ifjScanner->source);
                }
            }
            else
            {
                if (ifjLength >= ifjCapacity - 1)
                {
                    ifjCapacity *= 2;
                    char *ifjNewBuf = (char *)realloc(ifjBuffer, ifjCapacity);
                    if (!ifjNewBuf)
                    {
                        free(ifjBuffer);
                        return 1;
                    }
                    ifjBuffer = ifjNewBuf;
                }
                ifjBuffer[ifjLength++] = '"';
                ungetc(ifjNext1, ifjScanner->source);
            }
        }
        else
        {
            if (ifjChar == '\n')
            {
                ifjScanner->line++;
                if (ifjFirstLine)
                {
                    ifjFirstLine = false;
                    continue;  // Skip first newline
                }
            }

            if (ifjLength >= ifjCapacity - 1)
            {
                ifjCapacity *= 2;
                char *ifjNewBuf = (char *)realloc(ifjBuffer, ifjCapacity);
                if (!ifjNewBuf)
                {
                    free(ifjBuffer);
                    return 1;
                }
                ifjBuffer = ifjNewBuf;
            }
            ifjBuffer[ifjLength++] = (char)ifjChar;
        }
    }

    free(ifjBuffer);
    return 1;  // EOF before closing """
}

// =================== NUMBER PROCESSING ===================

/**
 * @brief Read numeric literal (int or float)
 * @param ifjScanner Scanner state
 * @param ifjToken Token to fill
 * @param ifjFirstChar First character already read
 * @return 0 on success, 1 on error
 */
static int ifjReadNumber(Scanner *ifjScanner, Token *ifjToken, int ifjFirstChar)
{
    size_t ifjCapacity = 32;
    size_t ifjLength = 0;
    char *ifjBuffer = (char *)malloc(ifjCapacity);
    if (!ifjBuffer) return 1;

    ifjBuffer[ifjLength++] = (char)ifjFirstChar;
    bool ifjIsFloat = false;
    bool ifjIsHex = false;

    // Check for hex literal (0x)
    if (ifjFirstChar == '0')
    {
        int ifjNext = fgetc(ifjScanner->source);
        if (ifjNext == 'x' || ifjNext == 'X')
        {
            ifjIsHex = true;
            if (ifjLength >= ifjCapacity - 1)
            {
                ifjCapacity *= 2;
                char *ifjNewBuf = (char *)realloc(ifjBuffer, ifjCapacity);
                if (!ifjNewBuf)
                {
                    free(ifjBuffer);
                    return 1;
                }
                ifjBuffer = ifjNewBuf;
            }
            ifjBuffer[ifjLength++] = (char)ifjNext;
        }
        else
        {
            ungetc(ifjNext, ifjScanner->source);
        }
    }

    int ifjChar;
    while ((ifjChar = fgetc(ifjScanner->source)) != EOF)
    {
        if (ifjIsHex)
        {
            if (!isxdigit(ifjChar))
            {
                ungetc(ifjChar, ifjScanner->source);
                break;
            }
        }
        else if (isdigit(ifjChar))
        {
            // Continue
        }
        else if (ifjChar == '.')
        {
            if (ifjIsFloat)
            {
                free(ifjBuffer);
                return 1;  // Multiple dots
            }
            ifjIsFloat = true;
        }
        else if (ifjChar == 'e' || ifjChar == 'E')
        {
            ifjIsFloat = true;
            if (ifjLength >= ifjCapacity - 1)
            {
                ifjCapacity *= 2;
                char *ifjNewBuf = (char *)realloc(ifjBuffer, ifjCapacity);
                if (!ifjNewBuf)
                {
                    free(ifjBuffer);
                    return 1;
                }
                ifjBuffer = ifjNewBuf;
            }
            ifjBuffer[ifjLength++] = (char)ifjChar;

            // Check for optional sign
            int ifjSign = fgetc(ifjScanner->source);
            if (ifjSign == '+' || ifjSign == '-')
            {
                if (ifjLength >= ifjCapacity - 1)
                {
                    ifjCapacity *= 2;
                    char *ifjNewBuf = (char *)realloc(ifjBuffer, ifjCapacity);
                    if (!ifjNewBuf)
                    {
                        free(ifjBuffer);
                        return 1;
                    }
                    ifjBuffer = ifjNewBuf;
                }
                ifjBuffer[ifjLength++] = (char)ifjSign;
            }
            else
            {
                ungetc(ifjSign, ifjScanner->source);
            }
            continue;
        }
        else
        {
            ungetc(ifjChar, ifjScanner->source);
            break;
        }

        if (ifjLength >= ifjCapacity - 1)
        {
            ifjCapacity *= 2;
            char *ifjNewBuf = (char *)realloc(ifjBuffer, ifjCapacity);
            if (!ifjNewBuf)
            {
                free(ifjBuffer);
                return 1;
            }
            ifjBuffer = ifjNewBuf;
        }
        ifjBuffer[ifjLength++] = (char)ifjChar;
    }

    // Check for hex numbers without numbers (0x...)
    if (ifjIsHex && ifjLength <= 2)
    {
        free(ifjBuffer);
        return 1;
    }

    // Check for leading zeros
    if (!ifjIsHex && !ifjIsFloat && ifjLength > 1 && ifjBuffer[0] == '0')
    {
        free(ifjBuffer);
        return 1;
    }

    ifjBuffer[ifjLength] = '\0';

    ifjToken->value = ifjAllocTokenValue();
    if (!ifjToken->value)
    {
        free(ifjBuffer);
        return 1;
    }

    if (ifjIsFloat)
    {
        ifjToken->type = FLOAT_LITERAL;
        ifjToken->value->floatVal = strtod(ifjBuffer, NULL);
    }
    else
    {
        ifjToken->type = INT_LITERAL;
        ifjToken->value->intVal = strtoll(ifjBuffer, NULL, ifjIsHex ? 16 : 10);
    }

    free(ifjBuffer);
    return 0;
}

// ==================== COMMENT HANDLING ====================

/**
 * @brief Skip line comment
 * @param ifjScanner Scanner state
 */
static void ifjSkipLineComment(Scanner *ifjScanner)
{
    int ifjChar;
    while ((ifjChar = fgetc(ifjScanner->source)) != EOF && ifjChar != '\n')
    {
        // Skip until newline
    }
    if (ifjChar == '\n')
    {
        ifjScanner->line++;
    }
}

/**
 * @brief Skip block comment (supports nesting)
 * @param ifjScanner Scanner state
 * @return 0 on success, 1 on error (unterminated comment)
 */
static int ifjSkipBlockComment(Scanner *ifjScanner)
{
    int ifjDepth = 1;
    int ifjChar;

    while (ifjDepth > 0 && (ifjChar = fgetc(ifjScanner->source)) != EOF)
    {
        if (ifjChar == '\n')
        {
            ifjScanner->line++;
        }
        else if (ifjChar == '/')
        {
            int ifjNext = fgetc(ifjScanner->source);
            if (ifjNext == '*')
            {
                ifjDepth++;
            }
            else
            {
                ungetc(ifjNext, ifjScanner->source);
            }
        }
        else if (ifjChar == '*')
        {
            int ifjNext = fgetc(ifjScanner->source);
            if (ifjNext == '/')
            {
                ifjDepth--;
            }
            else
            {
                ungetc(ifjNext, ifjScanner->source);
            }
        }
    }

    return (ifjDepth == 0) ? 0 : 1;
}

// ==================== MAIN INTERNAL TOKEN GETTER ===================

int getRawToken(Scanner *ifjScanner, Token *ifjToken)
{
    memset(ifjToken, 0, sizeof(Token));
    ifjToken->line = ifjScanner->line;

    int ifjChar;

    // Skip whitespace and comments
    while (true)
    {
        ifjChar = fgetc(ifjScanner->source);

        if (ifjChar == EOF)
        {
            ifjToken->type = EOF_TOKEN;
            return 0;
        }

        // Skip whitespace (not newline)
        if (ifjIsWhitespace(ifjChar))
        {
            continue;
        }
        if (ifjChar == '\r') continue;

        // Handle newline
        if (ifjChar == '\n')
        {
            ifjScanner->line++;
            ifjToken->type = EOL;
            ifjToken->line = ifjScanner->line;
            return 0;
        }

        // Handle comments
        if (ifjChar == '/')
        {
            int ifjNext = fgetc(ifjScanner->source);
            if (ifjNext == '/')
            {
                ifjSkipLineComment(ifjScanner);
                ifjToken->type = EOL;
                ifjToken->line = ifjScanner->line;
                return 0;
            }
            else if (ifjNext == '*')
            {
                if (ifjSkipBlockComment(ifjScanner) != 0)
                {
                    ifjToken->type = TOKEN_ERROR;
                    return 1;
                }
                continue;
            }
            else
            {
                ungetc(ifjNext, ifjScanner->source);
                ifjToken->type = DIVIDE;
                return 0;
            }
        }

        break;
    }

    // Process tokens
    switch (ifjChar)
    {
        case '(':
            ifjToken->type = LPAR;
            return 0;
        case ')':
            ifjToken->type = RPAR;
            return 0;
        case '{':
            ifjToken->type = LCURLY;
            return 0;
        case '}':
            ifjToken->type = RCURLY;
            return 0;
        case ',':
            ifjToken->type = COMMA;
            return 0;
        case '.':
            ifjToken->type = DOT;
            return 0;
        case '+':
            ifjToken->type = PLUS;
            return 0;
        case '-':
            ifjToken->type = MINUS;
            return 0;
        case '*':
            ifjToken->type = MULTIPLY;
            return 0;
        case '?':
            ifjToken->type = TERNARY_QUESTION;
            return 0;
        case ':':
            ifjToken->type = TERNARY_COLON;
            return 0;
        case '=':
        {
            int ifjNext = fgetc(ifjScanner->source);
            if (ifjNext == '=')
            {
                ifjToken->type = IS_EQUAL;
            }
            else
            {
                ungetc(ifjNext, ifjScanner->source);
                ifjToken->type = ASSIGN;
            }
            return 0;
        }

        case '<':
        {
            int ifjNext = fgetc(ifjScanner->source);
            if (ifjNext == '=')
            {
                ifjToken->type = IS_SMALLER_OR_EQUAL;
            }
            else
            {
                ungetc(ifjNext, ifjScanner->source);
                ifjToken->type = IS_SMALLER;
            }
            return 0;
        }

        case '>':
        {
            int ifjNext = fgetc(ifjScanner->source);
            if (ifjNext == '=')
            {
                ifjToken->type = IS_BIGGER_OR_EQUAL;
            }
            else
            {
                ungetc(ifjNext, ifjScanner->source);
                ifjToken->type = IS_BIGGER;
            }
            return 0;
        }

        case '!':
        {
            int ifjNext = fgetc(ifjScanner->source);
            if (ifjNext == '=')
            {
                ifjToken->type = IS_NOT_EQUAL;
                return 0;
            }
            else
            {
                ungetc(ifjNext, ifjScanner->source);
                ifjToken->type = LOGICAL_NOT;
                return 0;
            }
        }

        case '&':
        {
            int ifjNext = fgetc(ifjScanner->source);
            if (ifjNext == '&')
            {
                ifjToken->type = LOGICAL_AND;
                return 0;
            }
            else
            {
                ifjToken->type = TOKEN_ERROR;
                return 1;
            }
        }

        case '|':
        {
            int ifjNext = fgetc(ifjScanner->source);
            if (ifjNext == '|')
            {
                ifjToken->type = LOGICAL_OR;
                return 0;
            }
            else
            {
                ifjToken->type = TOKEN_ERROR;
                return 1;
            }
        }

        case '"':
        {
            // Check for multiline string
            int ifjNext1 = fgetc(ifjScanner->source);
            if (ifjNext1 == '"')
            {
                int ifjNext2 = fgetc(ifjScanner->source);
                if (ifjNext2 == '"')
                {
                    return ifjReadMultilineString(ifjScanner, ifjToken);
                }
                else
                {
                    ungetc(ifjNext2, ifjScanner->source);
                    ungetc(ifjNext1, ifjScanner->source);
                    // Empty string
                    ifjToken->type = STRING_LITERAL;
                    ifjToken->value = ifjAllocTokenValue();
                    if (!ifjToken->value) return 1;
                    ifjToken->value->stringVal = (char *) malloc(1);    // Because empty string also needs '\0'
                    if (!ifjToken->value->stringVal) return 1;
                    ifjToken->value->stringVal[0] = '\0';
                    return 0;
                }
            }
            else
            {
                ungetc(ifjNext1, ifjScanner->source);
                return ifjReadString(ifjScanner, ifjToken);
            }
        }

        default:
        {
            // Identifiers and keywords
            if (ifjIsIdentifierStart(ifjChar))
            {
                size_t ifjCapacity = 32;
                size_t ifjLength = 0;
                char *ifjBuffer = (char *)malloc(ifjCapacity);
                if (!ifjBuffer) return 1;

                ifjBuffer[ifjLength++] = (char)ifjChar;

                // Check for global identifier (__xxx)
                bool ifjIsGlobal = false;
                if (ifjChar == '_')
                {
                    int ifjNext = fgetc(ifjScanner->source);
                    if (ifjNext == '_')
                    {
                        ifjIsGlobal = true;
                        if (ifjLength >= ifjCapacity - 1)
                        {
                            ifjCapacity *= 2;
                            char *ifjNewBuf = (char *)realloc(ifjBuffer, ifjCapacity);
                            if (!ifjNewBuf)
                            {
                                free(ifjBuffer);
                                return 1;
                            }
                            ifjBuffer = ifjNewBuf;
                        }
                        ifjBuffer[ifjLength++] = (char)ifjNext;
                    }
                    else
                    {
                        ungetc(ifjNext, ifjScanner->source);
                    }
                }

                // Read rest of identifier
                while ((ifjChar = fgetc(ifjScanner->source)) != EOF && ifjIsIdentifierPart(ifjChar))
                {
                    if (ifjLength >= ifjCapacity - 1)
                    {
                        ifjCapacity *= 2;
                        char *ifjNewBuf = (char *)realloc(ifjBuffer, ifjCapacity);
                        if (!ifjNewBuf)
                        {
                            free(ifjBuffer);
                            return 1;
                        }
                        ifjBuffer = ifjNewBuf;
                    }
                    ifjBuffer[ifjLength++] = (char)ifjChar;
                }
                ungetc(ifjChar, ifjScanner->source);

                ifjBuffer[ifjLength] = '\0';

                if (ifjIsGlobal)
                {
                    ifjToken->type = GLOBAL_IDENTIFIER;
                }
                else
                {
                    ifjToken->type = identifyKeyword(ifjBuffer);
                }

                ifjToken->value = ifjAllocTokenValue();
                if (!ifjToken->value)
                {
                    free(ifjBuffer);
                    return 1;
                }
                ifjToken->value->stringVal = ifjBuffer;
                return 0;
            }

            // Numbers
            if (isdigit(ifjChar))
            {
                return ifjReadNumber(ifjScanner, ifjToken, ifjChar);
            }

            // Unknown character
            ifjToken->type = TOKEN_ERROR;
            return 1;
        }
    }
}

// ==================== PUBLIC TOKEN GETTER ===================

int getNextToken(Scanner *ifjScanner, Token *ifjToken)
{
    if (ifjScanner->isLookingAhead)
    {
        *ifjToken = ifjScanner->LookAheadToken;
        ifjScanner->isLookingAhead = false;
        memset(&ifjScanner->LookAheadToken, 0, sizeof(Token));

        if (ifjToken->type == EOL)
        {
            ifjScanner->lastWasEOL = true;
        }
        else
        {
            ifjScanner->lastWasEOL = false;
        }
        return 0;
    }

    int ifjResult = getRawToken(ifjScanner, ifjToken);
    if (ifjResult != 0)
    {
        return ifjResult;
    }

    // Filter multiple consecutive EOLs
    if (ifjToken->type == EOL)
    {
        if (ifjScanner->lastWasEOL)
        {
            // Skip this EOL and get next token
            return getNextToken(ifjScanner, ifjToken);
        }
        ifjScanner->lastWasEOL = true;
    }
    else
    {
        ifjScanner->lastWasEOL = false;
    }

    return 0;
}

int lookAhead(Scanner *ifjScanner, Token *ifjToken)
{
    if (ifjScanner->isLookingAhead)
    {
        *ifjToken = ifjScanner->LookAheadToken;
        return 0;
    }

    int ifjResult = getNextToken(ifjScanner, &ifjScanner->LookAheadToken);
    if (ifjResult != 0)
    {
        return ifjResult;
    }

    ifjScanner->isLookingAhead = true;
    *ifjToken = ifjScanner->LookAheadToken;
    return 0;
}

/**
 * @brief Reads and validates the mandatory prologue: import "ifj25" for Ifj
 * @param ifjScanner Scanner state
 * @return 0 if valid prologue, 1 on lexical/syntax error
 */
int readPrologue(Scanner *ifjScanner)
{
    Token ifjToken;

    // 1. import
    if (getNextToken(ifjScanner, &ifjToken) != 0)
    {
        return 1;
    }
    if (ifjToken.type != KW_IMPORT)
    {
        freeToken(&ifjToken);
        return 1;
    }
    freeToken(&ifjToken);

    // 2. "ifj25"
    if (getNextToken(ifjScanner, &ifjToken) != 0)
    {
        return 1;
    }
    if (ifjToken.type != STRING_LITERAL)
    {
        freeToken(&ifjToken);
        return 1;
    }
    if (!ifjToken.value || !ifjToken.value->stringVal ||
        strcmp(ifjToken.value->stringVal, "ifj25") != 0)
    {
        freeToken(&ifjToken);
        return 1;
    }
    freeToken(&ifjToken);

    // 3. for
    if (getNextToken(ifjScanner, &ifjToken) != 0)
    {
        return 1;
    }
    if (ifjToken.type != KW_FOR)
    {
        freeToken(&ifjToken);
        return 1;
    }
    freeToken(&ifjToken);

    // 4. Ifj
    if (getNextToken(ifjScanner, &ifjToken) != 0)
    {
        return 1;
    }
    if (ifjToken.type != KW_IFJ)
    {
        freeToken(&ifjToken);
        return 1;
    }
    freeToken(&ifjToken);

    // 5. EOL or EOF (prologue must end with newline)
    if (getNextToken(ifjScanner, &ifjToken) != 0)
    {
        return 1;
    }
    if (ifjToken.type != EOL && ifjToken.type != EOF_TOKEN)
    {
        freeToken(&ifjToken);
        return 1;
    }
    freeToken(&ifjToken);

    ifjScanner->prologueRead = true;
    return 0;
}
