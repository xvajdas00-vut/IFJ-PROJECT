/**
 * @file parser.h
 * @author Filip Knapo (xknapof00)
 * @brief
 * @version 0.1
 * @date 2025-10-29
 *
 * @copyright Copyright (c) 2025
 *
 */

#include "parser.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "error.h"

/* ----------------------------------------------------- */
/* This part is only for testing (printing)              */
/* ----------------------------------------------------- */

const char* tokenTypeStr(TokenType type)
{
    switch (type)
    {
        // --- KEYWORDS ---
        case KW_CLASS:
            return "KW_CLASS";
        case KW_IF:
            return "KW_IF";
        case KW_ELSE:
            return "KW_ELSE";
        case KW_IS:
            return "KW_IS";
        case KW_VAL_NULL:
            return "KW_VAL_NULL";
        case KW_RETURN:
            return "KW_RETURN";
        case KW_VAR:
            return "KW_VAR";
        case KW_WHILE:
            return "KW_WHILE";
        case KW_IFJ:
            return "KW_IFJ";
        case KW_STATIC:
            return "KW_STATIC";
        case KW_IMPORT:
            return "KW_IMPORT";
        case KW_FOR:
            return "KW_FOR";
        case KW_TYPE_NUM:
            return "KW_TYPE_NUM";
        case KW_TYPE_STRING:
            return "KW_TYPE_STRING";
        case KW_TYPE_NULL:
            return "KW_TYPE_NULL";
        case KW_TYPE_BOOL:
            return "KW_TYPE_BOOL";

        // --- SYMBOLS ---
        case LPAR:
            return "LPAR";
        case RPAR:
            return "RPAR";
        case LCURLY:
            return "LCURLY";
        case RCURLY:
            return "RCURLY";
        case COMMA:
            return "COMMA";
        case ASSIGN:
            return "ASSIGN";
        case DOT:
            return "DOT";
        case EOL:
            return "EOL";
        case EOF_TOKEN:
            return "EOF";

        // --- OPERATORS ---
        case PLUS:
            return "PLUS";
        case MINUS:
            return "MINUS";
        case MULTIPLY:
            return "MULTIPLY";
        case DIVIDE:
            return "DIVIDE";
        case IS_SMALLER:
            return "IS_SMALLER";
        case IS_BIGGER:
            return "IS_BIGGER";
        case IS_SMALLER_OR_EQUAL:
            return "IS_SMALLER_OR_EQUAL";
        case IS_BIGGER_OR_EQUAL:
            return "IS_BIGGER_OR_EQUAL";
        case IS_EQUAL:
            return "IS_EQUAL";
        case IS_NOT_EQUAL:
            return "IS_NOT_EQUAL";

        // --- LITERALS / IDENTIFIERS ---
        case IDENTIFIER:
            return "IDENTIFIER";
        case GLOBAL_IDENTIFIER:
            return "GLOBAL_IDENTIFIER";
        case INT_LITERAL:
            return "INT_LITERAL";
        case FLOAT_LITERAL:
            return "FLOAT_LITERAL";
        case STRING_LITERAL:
            return "STRING_LITERAL";
        case MULTILINE_STRING_LITERAL:
            return "MULTILINE_STRING_LITERAL";

        // --- ERROR ---
        case TOKEN_ERROR:
            return "TOKEN_ERROR";

        default:
            return "UNKNOWN";
    }
}

void printTokenValue(Token* token)
{
    if (!token->value)
    {
        printf("NULL");
        return;
    }

    switch (token->type)
    {
        case INT_LITERAL:
            printf("%lld", token->value->intVal);
            break;
        case FLOAT_LITERAL:
            printf("%f", token->value->floatVal);
            break;
        case IDENTIFIER:
        case GLOBAL_IDENTIFIER:
        case STRING_LITERAL:
        case MULTILINE_STRING_LITERAL:
            printf("%s", token->value->stringVal);
            break;
        case KW_VAL_NULL:
        case KW_TYPE_NULL:
            printf("null");
            break;
        case EOF_TOKEN:
            printf("EOF");
            break;
        default:
            printf("N/A");  // For keywords, operators, symbols
            break;
    }
}

void printToken(Token* token)
{
    printf("Token: ");
    printTokenValue(token);
    printf("\tType: %s\tLine: %d\n", tokenTypeStr(token->type), token->line);
}

/* ----------------------------------------------------- */
/* Parser functions                                      */
/* ----------------------------------------------------- */

/**
 * @brief Initialization of Parser Struct
 *
 * @param scanner - pointer to Scanner state
 * @return Parser* - pointer to initialized Parser struct
 */
Parser* parserInit(Scanner* scanner)
{
    Parser* parser = malloc(sizeof(Parser));

    if (!parser) errorExit(INTERNAL_ERROR, "Unable to allocate space for Parser", 0, NULL);

    parser->scanner = scanner;
    getNextToken(scanner, &parser->current);
    parser->root = NULL;
    return parser;
}

/**
 * @brief Function used to get new token and set is as current in parser
 *
 * @param parser - pointer to parser struct
 */
void parserAdvance(Parser* parser)
{
    getNextToken(parser->scanner, &parser->current);
}

/**
 * @brief Function validating current token with TokenType
 *
 * @param parser - pointer to Parser struct
 * @param type  - TokenType used to validate Gramar
 * @return true - TokenType and current  token are SAME
 * @return false - TokenType and current token are NOT SAME
 */

bool parserValidate(Parser* parser, TokenType type)
{
    return parser->current.type == type;
}

/* ----------------------------------------------------- */
/* SLL Functions                                         */
/* ----------------------------------------------------- */

SLList* listInit(void)
{
    SLList* list = malloc(sizeof(SLList));
    if (!list) errorExit(INTERNAL_ERROR, "Unable to allocate space for SLList", 0, NULL);

    list->count = 0;
    list->firstItem = NULL;
    list->lastItem = NULL;
    return list;
}

void listAppend(SLList* list, AstNode* node)
{
    ListItem* item = malloc(sizeof(ListItem));
    if (!item) errorExit(INTERNAL_ERROR, "Unable to allocate space for Parser", 0, NULL);

    item->item = node;
    item->next = NULL;

    if (list->lastItem)
        list->lastItem->next = item;
    else
        list->firstItem = item;

    list->lastItem = item;
    list->count++;
}

void listDispose(SLList* list)
{
    ListItem* listItem = list->firstItem;
    while (listItem)
    {
        astDispose(listItem->item);
        ListItem* temp = listItem->next;
        free(listItem);
        listItem = temp;
    }

    free(list);
    list = NULL;
}

/* ----------------------------------------------------- */
/* AST Functions                                         */
/* ----------------------------------------------------- */

AstNode* astInit(void)
{
    return NULL;
}

void astDispose(AstNode* tree)
{
    if (tree->type < 7)
    {
        AstBin* data = tree->data;
        if (!data) return;

        astDispose(data->left);
        astDispose(data->right);
        free(data);
    }
    else
    {
        AstN* data = tree->data;
        if (!data) return;
        listDispose(data->stmtList);
        free(data);
    }
    free(tree);
}

AstNode* astCreateNode(AstNodeType type)
{
    AstNode* node = malloc(sizeof(AstNode));
    if (!node) errorExit(INTERNAL_ERROR, "Unable to allocate space for Node", 0, NULL);

    node->type = type;
    switch (type)
    {
        case AST_CLASS_DEC:
        case AST_VAR_DEC:
        case AST_VAR_ASSIGN:
        case AST_EXPRESSION:
        case AST_RETURN:
        case AST_FUN_DEC:
        case AST_FUN_SET:
        case AST_FUN_GET:
        case AST_FUN_CALL:
        case AST_IF_STMT:
        case AST_IF_ELSE_STMT:
        case AST_ELSE_STMT:
        case AST_IFJ:
        case AST_OPERATOR:
        {
            AstBin* data = malloc(sizeof(AstBin));
            if (!data) errorExit(INTERNAL_ERROR, "Unable to allocate space for Node", 0, NULL);
            node->data = data;
            data->left = NULL;
            data->right = NULL;
            break;
        }

        case AST_BLOCK:
        case AST_PARAMS:
        {
            SLList* list = listInit();
            AstN* data = malloc(sizeof(AstN));
            if (!data) errorExit(INTERNAL_ERROR, "Unable to allocate space for Node", 0, NULL);
            node->data = data;
            data->stmtList = list;
            break;
        }

        case AST_IDENTIFIER:
        case AST_LITERAL:
            break;

        default:
            errorExit(INTERNAL_ERROR, "Uknown type of AST node", 0, NULL);
    }

    return node;
}

/* ----------------------------------------------------- */
/* AST STACK FUNCTIONS                                   */
/* ----------------------------------------------------- */

void astStackInit(AstStack* stack, int capacity)
{
    if (stack == NULL)
    {
        errorExit(INTERNAL_ERROR, "Invalid pointer to AST_STACK", 0, NULL);
    }
    else
    {
        stack->array = malloc(sizeof(char) * capacity);

        if (stack->array != NULL)
        {
            stack->topIndex = -1;
        }
    }
}

/**
 * Vrací nenulovou hodnotu, je-li zásobník prázdný, jinak vrací hodnotu 0.
 * Funkci implementujte jako jediný příkaz.
 * Vyvarujte se zejména konstrukce typu "if ( cond ) b=true else b=false".
 *
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 *
 * @returns true v případě, že je zásobník prázdný, jinak false
 */
bool astStackIsEmpty(AstStack* stack)
{
    return stack->topIndex == -1;
}

/**
 * Vrací nenulovou hodnotu, je-li zásobník plný, jinak vrací hodnotu 0.
 * Dejte si zde pozor na častou programátorskou chybu "o jedničku" a dobře se
 * zamyslete, kdy je zásobník plný, jestliže může obsahovat nejvýše STACK_SIZE
 * prkvů a první prvek je vložen na pozici 0.
 *
 * Funkci implementujte jako jediný příkaz.
 *
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 *
 * @returns true v případě, že je zásobník plný, jinak false
 */
bool astStackIsFull(const AstStack* stack)
{
    return stack->topIndex == ASTSTACK_MAX - 1;
}

/**
 * Vrací znak z vrcholu zásobníku prostřednictvím parametru dataPtr.
 * Tato operace ale prvek z vrcholu zásobníku neodstraňuje.
 * Volání operace Top při prázdném zásobníku je nekorektní a ošetřete ho voláním
 * procedury Stack_Error(SERR_TOP).
 *
 * Pro ověření, zda je zásobník prázdný, použijte dříve definovanou funkci
 * Stack_IsEmpty.
 *
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 * @param dataPtr Ukazatel na cílovou proměnnou
 */
AstNode* astStackTop(AstStack* stack)
{
    if (astStackIsEmpty(stack))
    {
        errorExit(INTERNAL_ERROR, "Nothing on top of stack", 0, NULL);
        return NULL;
    }
    else
    {
        return stack->array[stack->topIndex];
    }
}

/**
 * Odstraní prvek z vrcholu zásobníku. Pro ověření, zda je zásobník prázdný,
 * použijte dříve definovanou funkci Stack_IsEmpty.
 *
 * Vyvolání operace Pop při prázdném zásobníku je sice podezřelé a může
 * signalizovat chybu v algoritmu, ve kterém je zásobník použit, ale funkci
 * pro ošetření chyby zde nevolejte (můžeme zásobník ponechat prázdný).
 * Spíše než volání chyby by se zde hodilo vypsat varování, což však pro
 * jednoduchost neděláme.
 *
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 */
AstNode* astStackPop(AstStack* stack)
{
    if (!astStackIsEmpty(stack))
    {
        stack->topIndex--;
        return stack->array[stack->topIndex + 1];
    }
    return NULL;
}

/**
 * Vloží znak na vrchol zásobníku. Pokus o vložení prvku do plného zásobníku
 * je nekorektní a ošetřete ho voláním procedury Stack_Error(SERR_PUSH).
 *
 * Pro ověření, zda je zásobník plný, použijte dříve definovanou
 * funkci Stack_IsFull.
 *
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 * @param data Znak k vložení
 */

void astStackPush(AstStack* stack, AstNode* node)
{
    if (astStackIsFull(stack))
    {
        errorExit(INTERNAL_ERROR, "Couldnt push to AST_STACK. Stack is FULL", 0, NULL);
    }
    else
    {
        stack->topIndex++;
        stack->array[stack->topIndex] = node;
    }
}

/**
 * Zruší a uvolní dynamicky alokované prostředky struktury.
 * Uvede zásobník do prázdného stavu.
 *
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 */
void astStackDispose(AstStack* stack)
{
    stack->array = NULL;
    stack->topIndex = -1;
}

/* ----------------------------------------------------- */
/* Parser Gramatic Functions                             */
/* ----------------------------------------------------- */

void parseProgram(Parser* parser)
{
    printf("\n PARSE PROGRAM\n");
    parserAdvance(parser);
    parser->root = parseClassDec(parser);
    parserAdvance(parser);
    parserAdvance(parser);
    if (!parserValidate(parser, EOF_TOKEN))
        errorExit(SYNTAX_ERROR, "Invalid syntax expected EOF", parser->current.line,
                  &parser->current);
}

AstNode* parseClassDec(Parser* parser)
{
    printf("\n PARSE CLASS DEC\n");
    printToken(&parser->current);
    if (!parserValidate(parser, KW_CLASS))
        errorExit(SYNTAX_ERROR, "Invalid syntax expected 'class'", parser->current.line,
                  &parser->current);

    parserAdvance(parser);
    printToken(&parser->current);
    if (!parserValidate(parser, IDENTIFIER))
        errorExit(SYNTAX_ERROR, "Invalid syntax expected identifier", parser->current.line,
                  &parser->current);

    parserAdvance(parser);
    printToken(&parser->current);
    AstNode* node = astCreateNode(AST_CLASS_DEC);
    AstBin* data = node->data;
    node->token = parser->current;
    data->right = parseBlock(parser);
    return node;
}

AstNode* parseBlock(Parser* parser)
{
    printf("\n PARSE BLOCK\n");
    if (!parserValidate(parser, LCURLY))
        errorExit(SYNTAX_ERROR, "Invalid syntax expected '{'", parser->current.line,
                  &parser->current);

    parserAdvance(parser);
    printToken(&parser->current);
    if (!parserValidate(parser, EOL))
        errorExit(SYNTAX_ERROR, "Invalid Syntax expected new line", parser->current.line,
                  &parser->current);

    parserAdvance(parser);
    AstNode* node = astCreateNode(AST_BLOCK);
    AstN* data = node->data;
    parseStList(parser, data->stmtList);
    return node;
}

void parseStList(Parser* parser, SLList* list)
{
    printf("\n PARSE STATMENT LIST\n");
    AstNode* node;
    bool isStatement = true;

    while (isStatement)
    {
        if (parserValidate(parser, KW_IFJ))
        {
            node = parseIfj(parser);
            listAppend(list, node);
            parserAdvance(parser);
        }
        else if (parserValidate(parser, LCURLY))
        {
            node = parseBlock(parser);
            listAppend(list, node);
            parserAdvance(parser);
        }
        else if (parserValidate(parser, KW_RETURN))
        {
            node = parseReturn(parser);
            listAppend(list, node);
            parserAdvance(parser);
        }
        else if (parserValidate(parser, KW_STATIC))
        {
            node = parseFunDec(parser);
            listAppend(list, node);
            parserAdvance(parser);
        }
        else if (parserValidate(parser, KW_IF))
        {
            node = parseIf(parser);
            listAppend(list, node);
            parserAdvance(parser);
            // while (parserValidate(parser, KW_IF_ELSE))  // Add KW_IF_ELSE then change it here
            //{
            //     node = parseIfElse;
            //     listAppend(list, node);
            // }

            if (parserValidate(parser, KW_ELSE))
            {
                node = parseElse(parser);
                listAppend(list, node);
                parserAdvance(parser);
            }
        }
        else if (parserValidate(parser, KW_VAR))
        {
            node = parseVarDec(parser);
            listAppend(list, node);
            parserAdvance(parser);
        }
        else if (parserValidate(parser, IDENTIFIER) || parserValidate(parser, GLOBAL_IDENTIFIER))
        {
            node = parseVarAssign(parser);
            listAppend(list, node);
            parserAdvance(parser);
        }
        else if (parserValidate(parser, EOL))
        {
            printToken(&parser->current);
            parserAdvance(parser);
            continue;
        }

        else
        {
            break;
        }
    }
}

AstNode* parseFunDec(Parser* parser)
{
    printf("\n PARSE FUN DEC\n");

    AstNode* node = astCreateNode(AST_FUN_DEC);
    AstBin* data = node->data;
    printToken(&parser->current);

    if (!parserValidate(parser, KW_STATIC))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected 'static'", parser->current.line,
                  &parser->current);
    parserAdvance(parser);
    printToken(&parser->current);

    if (!parserValidate(parser, IDENTIFIER))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected function name", parser->current.line,
                  &parser->current);
    node->token = parser->current;
    parserAdvance(parser);
    printToken(&parser->current);

    if (parserValidate(parser, LPAR))
    {
        parserAdvance(parser);
        data->left = parseParams(parser);
        if (!parserValidate(parser, RPAR))
            errorExit(SYNTAX_ERROR, "Invalid syntax, expected ')'", parser->current.line,
                      &parser->current);

        parserAdvance(parser);
        printToken(&parser->current);
        data->right = parseBlock(parser);
    }
    else if (parserValidate(parser, ASSIGN))
    {
        AstNode* params = astCreateNode(AST_PARAMS);
        AstN* paramsData = params->data;
        data->left = params;

        parserAdvance(parser);
        printToken(&parser->current);
        if (!parserValidate(parser, LPAR))
            errorExit(SYNTAX_ERROR, "Invalid syntax, expected '('", parser->current.line,
                      &parser->current);

        parserAdvance(parser);
        printToken(&parser->current);
        if (!parserValidate(parser, IDENTIFIER) && !parserValidate(parser, GLOBAL_IDENTIFIER))
            errorExit(SYNTAX_ERROR, "Invalid syntax, expected ID after '('", parser->current.line,
                      &parser->current);

        AstNode* leaf = astCreateNode(AST_IDENTIFIER);
        leaf->token = parser->current;
        listAppend(paramsData->stmtList, leaf);
        if (!parserValidate(parser, RPAR))
            errorExit(SYNTAX_ERROR, "Invalid syntax, expected ')'", parser->current.line,
                      &parser->current);
    }
    else if (parserValidate(parser, LCURLY))
    {
        data->right = parseBlock(parser);
    }
    else
    {
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected '(' or '=' or '{' after identifier",
                  parser->current.line, &parser->current);
    }
    return node;
}
AstNode* parseParams(Parser* parser)
{
    printf("\nPARSE PARAMS\n");
    AstNode* node = astCreateNode(AST_PARAMS);
    AstN* data = node->data;

    printToken(&parser->current);

    switch (parser->current.type)
    {
        case IDENTIFIER:
        case GLOBAL_IDENTIFIER:
        case INT_LITERAL:
        case STRING_LITERAL:
        case MULTILINE_STRING_LITERAL:
        case FLOAT_LITERAL:
            AstNode* leaf = astCreateNode(AST_IDENTIFIER);
            leaf->token = parser->current;
            listAppend(data->stmtList, leaf);
            printToken(&parser->current);
            parserAdvance(parser);
            while (parserValidate(parser, COMMA))
            {
                parserAdvance(parser);
                printToken(&parser->current);
                AstNode* leaf = astCreateNode(AST_IDENTIFIER);
                leaf->token = parser->current;
                listAppend(data->stmtList, leaf);
                parserAdvance(parser);
            }
            return node;
            break;

        default:
            return NULL;

            break;
    }
}

AstNode* parseFunCall(Parser* parser)
{
    printf("\nPARSE FUN CALL\n");
    printToken(&parser->current);

    if (!parserValidate(parser, IDENTIFIER))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected function identifier",
                  parser->current.line, &parser->current);

    parserAdvance(parser);
    printToken(&parser->current);

    if (!parserValidate(parser, LPAR))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected '(' after identifier",
                  parser->current.line, &parser->current);
    parserAdvance(parser);

    AstNode* node = astCreateNode(AST_FUN_CALL);
    AstBin* data = node->data;
    data->right = parseExp(parser);

    printToken(&parser->current);
    if (parserValidate(parser, RPAR))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected ')' after '(' or parameters",
                  parser->current.line, &parser->current);

    parserAdvance(parser);
    if (parserValidate(parser, EOL))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected ')' after '(' or parameters",
                  parser->current.line, &parser->current);

    return node;
}

AstNode* parseIfj(Parser* parser)
{
    printf("\nPARSER IFJ\n");
    parserAdvance(parser);
    printToken(&parser->current);

    if (!parserValidate(parser, DOT))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected '.' after 'Ifj'", parser->current.line,
                  &parser->current);

    parserAdvance(parser);

    if (parserValidate(parser, EOL))
    {
        printToken(&parser->current);
        parserAdvance(parser);
    }
    AstNode* node = astCreateNode(AST_IFJ);
    AstBin* data = node->data;
    node->token = parser->current;
    data->right = parseFunCall(parser);
    return node;
}

AstNode* parseVarDec(Parser* parser)
{
    parserAdvance(parser);
    if (!parserValidate(parser, IDENTIFIER) && !parserValidate(parser, GLOBAL_IDENTIFIER))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected id after 'var'", parser->current.line,
                  &parser->current);

    AstNode* leaf = astCreateNode(AST_VAR_DEC);
    leaf->token = parser->current;
    return leaf;
}

AstNode* parseVarAssign(Parser* parser)
{
    AstNode* node = astCreateNode(AST_VAR_ASSIGN);
    AstNode* leaf = astCreateNode(AST_IDENTIFIER);
    AstBin* data = node->data;
    data->left = leaf;
    data->right = parseExp(parser);
    return node;
}

AstNode* parseReturn(Parser* parser)
{
    AstNode* node = astCreateNode(AST_RETURN);
    AstBin* data = node->data;
    data->right = parseExp(parser);
    return node;
}

AstNode* parseIf(Parser* parser)
{
    parserAdvance(parser);
    if (!parserValidate(parser, LPAR))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected '(' after 'if'", parser->current.line,
                  &parser->current);

    AstNode* node = astCreateNode(AST_IF_STMT);
    AstBin* data = node->data;
    data->left = parseExp(parser);
    data->right = parseBlock(parser);
    return node;
}

AstNode* parseIfElse(Parser* parser)
{
    (void)parser;
    return NULL;
}
AstNode* parseElse(Parser* parser)
{
    (void)parser;
    return NULL;
}

//* ----------------------------------------------------- */
//* ----------------------------------------------------- */
//* ----------------------------------------------------- */
//* ----------------------------------------------------- */
//*  -1 = shift, 1 = reduce, 0 = error
//*  rows = stack top, columns = current token
//* ----------------------------------------------------- */
//* ----------------------------------------------------- */
//* ----------------------------------------------------- */
//* ----------------------------------------------------- */

const int PRECEDENCE_TABLE[NUM_PRECEDENCE][NUM_PRECEDENCE] = {
    /*        id  is   (   )   *   /   +   -   <  <=   >  >=  ==  !=  &&  ||   $ */
    /* id */ {+1, +1, +0, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1},
    /* is */ {-1, +0, -1, +1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +1},
    /* (  */ {-1, -1, -1, +1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +0},
    /* )  */ {+1, +1, +0, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1},
    /* *  */ {-1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1},
    /* /  */ {-1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1},
    /* +  */ {-1, -1, -1, +1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1},
    /* -  */ {-1, -1, -1, +1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1},
    /* <  */ {-1, -1, -1, +1, -1, -1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1},
    /* <= */ {-1, -1, -1, +1, -1, -1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1},
    /* >  */ {-1, -1, -1, +1, -1, -1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1},
    /* >= */ {-1, -1, -1, +1, -1, -1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1},
    /* == */ {-1, -1, -1, +1, -1, -1, -1, -1, -1, -1, -1, -1, +1, +1, +1, +1, +1},
    /* != */ {-1, -1, -1, +1, -1, -1, -1, -1, -1, -1, -1, -1, +1, +1, +1, +1, +1},
    /* && */ {-1, -1, -1, +1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +1, +1, +1},
    /* || */ {-1, -1, -1, +1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +1, +1, +1},
    /* $  */ {-1, -1, -1, +0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +0}};

PrecedenceSymbol getPrecedenceSymbol(TokenType tokenType)
{
    printf("\nGET PRECEDENCE SYMBOL\n");
    switch (tokenType)
    {
        case IDENTIFIER:
        case GLOBAL_IDENTIFIER:
        case INT_LITERAL:
        case FLOAT_LITERAL:
        case STRING_LITERAL:
        case MULTILINE_STRING_LITERAL:
            return PREC_ID;

        case IS_EQUAL:
        case IS_NOT_EQUAL:
            return PREC_EQ;  // ==, !=
        case IS_SMALLER:
            return PREC_LT;
        case IS_SMALLER_OR_EQUAL:
            return PREC_LE;
        case IS_BIGGER:
            return PREC_GT;
        case IS_BIGGER_OR_EQUAL:
            return PREC_GE;

        case PLUS:
            return PREC_PLUS;
        case MINUS:
            return PREC_MINUS;
        case MULTIPLY:
            return PREC_MUL;
        case DIVIDE:
            return PREC_DIV;

        case LPAR:
            return PREC_LPAREN;

            // case AND:
            //     return PREC_AND;
            // case OR:
            //     return PREC_OR;

        case KW_IS:  // keyword `is`
            return PREC_IS;

        case EOL:  // nebo speciální end symbol
        case RPAR:
            return PREC_END;

        default:
            return NUM_PRECEDENCE;  // invalid / error
    }
}

AstNode* reduceExpression(AstStack* stack)
{
    // Popneme pravý operand
    AstNode* right = astStackPop(stack);
    if (!right) errorExit(SYNTAX_ERROR, "Reduce: Missing right operand", 0, NULL);

    // Popneme operátor
    AstNode* op = astStackPop(stack);
    if (!op) errorExit(SYNTAX_ERROR, "Reduce: Missing operator", 0, NULL);

    // Popneme levý operand
    AstNode* left = astStackPop(stack);
    if (!left) errorExit(SYNTAX_ERROR, "Reduce: Missing left operand", 0, NULL);

    // Nastavíme children přímo do existujícího operátorového node
    AstBin* binData = (AstBin*)op->data;
    binData->left = left;
    binData->right = right;

    //   // Semantická kontrola
    //   if (op->token.type == KW_IS)
    //   {
    //       if (!isVariable(left))
    //           errorExit(SEMANTIC_ERROR, "'is' left operand must be variable", 0, NULL);
    //       if (!isTypeToken(right->token))
    //           errorExit(SEMANTIC_ERROR, "'is' right operand must be type", 0, NULL);
    //       op->exprType = TYPE_BOOL;
    //   }
    //   else
    //   {
    //       op->exprType = getResultType(left->exprType, right->exprType, op->token.type);
    //   }
    //
    // Pushneme node zpět na stack
    astStackPush(stack, op);

    return op;
}

AstNode* parseExp(Parser* parser)
{
    printf("\nPARSE EXPRESSION\n");
    AstStack stack;
    astStackInit(&stack, ASTSTACK_MAX);
    if (!stack.array) return NULL;

    // PUSH FIRST NODE
    AstNode* node = NULL;
    switch (parser->current.type)
    {
        case IDENTIFIER:
        case GLOBAL_IDENTIFIER:
            node = astCreateNode(AST_IDENTIFIER);
            break;

        case INT_LITERAL:
        case FLOAT_LITERAL:
        case STRING_LITERAL:
        case MULTILINE_STRING_LITERAL:
            node = astCreateNode(AST_LITERAL);
            break;

        default:
            node = astCreateNode(AST_OPERATOR);  // ostatní operátory
            break;
    }
    node->token = parser->current;
    parserAdvance(parser);
    while (true)
    {
        printToken(&parser->current);

        // zjistíme precedence
        AstNode* top = astStackIsEmpty(&stack) ? NULL : astStackTop(&stack);
        int stackIdx = top ? getPrecedenceSymbol(top->token.type) : PREC_END;
        int currentIdx = getPrecedenceSymbol(parser->current.type);
        int action = PRECEDENCE_TABLE[stackIdx][currentIdx];
        AstNode* node = NULL;
        printf("\n%d, %d, %d\n", stackIdx, currentIdx, action);
        switch (parser->current.type)
        {
            case IDENTIFIER:
            case GLOBAL_IDENTIFIER:
                node = astCreateNode(AST_IDENTIFIER);
                break;

            case INT_LITERAL:
            case FLOAT_LITERAL:
            case STRING_LITERAL:
            case MULTILINE_STRING_LITERAL:
                node = astCreateNode(AST_LITERAL);
                break;

            default:
                node = astCreateNode(AST_OPERATOR);  // ostatní operátory
                break;
        }
        node->token = parser->current;

        if (action == -1)
        {
            printf("\nPUSH\n");
            astStackPush(&stack, node);
        }
        else if (action == 1)
        {
            printf("\nREDUCE\n");

            astStackPush(&stack, node);
            AstNode* reduced = reduceExpression(&stack);
            if (!reduced)
            {
                errorExit(SEM_TYPE, "Invalid expression", parser->current.line, NULL);
            }
            astStackPush(&stack, reduced);
        }
        else
        {
            printToken(&parser->current);
            errorExit(SYNTAX_ERROR, "Invalid token in expression", parser->current.line,
                      &parser->current);
        }
        if (!parserValidate(parser, EOL)) parserAdvance(parser);
    }
}