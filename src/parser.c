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
#include <string.h>

#include "error.h"
#include "semantic.h"
#include "utils.h"
/**
 * @brief Prints the contents of the AST stack for debugging
 *
 * @param stack Pointer to AstStack
 */
void astStackPrint(AstStack* stack)
{
    if (!stack || stack->topIndex < 0)
    {
        printf("[STACK] Empty\n");
        return;
    }

    printf("\n[STACK CONTENTS] (top = %d)\n", stack->topIndex);
    printf("-----------------------------\n");

    for (int i = stack->topIndex; i >= 0; i--)
    {
        AstNode* node = stack->array[i];
        printf("[%2d] ", i);

        if (node)
        {
            printToken(&node->token);
        }
        else
        {
            printf("(null node)");
        }

        printf("\n");
    }

    printf("-----------------------------\n\n");
}

void tokenDeepCopy(Token* src, Token* dst)
{
    if (!src || !dst) return;

    dst->type = src->type;
    dst->line = src->line;

    if (src->value)
    {
        dst->value = malloc(sizeof(TokenValue));
        if (!dst->value) return;

        dst->value->intVal = src->value->intVal;
        dst->value->floatVal = src->value->floatVal;

        if (src->value->stringVal)
        {
            dst->value->stringVal = malloc(strlen(src->value->stringVal) + 1);
            if (!dst->value->stringVal)
            {
                free(dst->value);
                dst->value = NULL;
                return;
            }
            strcpy(dst->value->stringVal, src->value->stringVal);
        }
        else
        {
            dst->value->stringVal = NULL;
        }
    }
    else
    {
        dst->value = NULL;
    }
}

/* -------------------------------------------------------------- */
/* Parser functions                                               */
/* -------------------------------------------------------------- */

/**
 * @brief Initialization of Parser Struct
 *
 * @param scanner - pointer to Scanner state
 * @return Parser* - pointer to initialized Parser struct
 */
Parser* parserInit(Scanner* scanner, SymTableStack* symStack)
{
    Parser* parser = malloc(sizeof(Parser));

    if (!parser) errorExit(INTERNAL_ERROR, "Unable to allocate space for Parser", 0, NULL);

    parser->scanner = scanner;
    parser->symStack = symStack;
    parser->lookAhead.type = NONE;
    parser->current.type = NONE;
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
    if (parser->current.type != NONE) freeToken(&parser->current);
    if (getNextToken(parser->scanner, &parser->current) == 1)
    {
        disposeScanner(parser->scanner);
        free(parser->scanner);
        free(parser);
        errorExit(LEXICAL_ERROR, "Invalid lexical type", 0, NULL);
    }
    printToken(&parser->current);
}

void parserLookAhead(Parser* parser)
{
    if (lookAhead(parser->scanner, &parser->lookAhead) == 1)
    {
        disposeScanner(parser->scanner);
        free(parser->scanner);
        free(parser);
        errorExit(LEXICAL_ERROR, "Invalid lexical type", 0, NULL);
    }
    printf("\nPARSER LOOK AHEAD ---> ");
    printToken(&parser->lookAhead);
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

/* -------------------------------------------------------------- */
/* SLL Functions                                                  */
/* -------------------------------------------------------------- */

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

/* -------------------------------------------------------------- */
/* AST Functions                                                  */
/* -------------------------------------------------------------- */

AstNode* astInit(void)
{
    return NULL;
}

void astDispose(AstNode* tree)
{
    switch (tree->type)
    {
        case AST_CLASS_DEC:
        case AST_VAR_DEC:
        case AST_VAR_ASSIGN:
        case AST_RETURN:
        case AST_EXPRESSION:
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
            AstBin* children = tree->children;
            if (!children) break;

            if (children->left) astDispose(children->left);
            if (children->right) astDispose(children->right);

            free(children);
            break;
        }

        case AST_BLOCK:
        case AST_PARAMS:
        {
            AstN* children = tree->children;
            if (!children) break;
            listDispose(children->childrenList);
            free(children);
            break;
        }

        case AST_IDENTIFIER:
        case AST_LITERAL:
            break;

        default:
            errorExit(INTERNAL_ERROR, "Uknown type of AST node", 0, NULL);
    }
    freeToken(&tree->token);
    free(tree);
}

AstNode* astCreateNode(AstNodeType type)
{
    AstNode* node = malloc(sizeof(AstNode));
    if (!node) errorExit(INTERNAL_ERROR, "Unable to allocate space for Node", 0, NULL);
    node->token.type = NONE;
    node->token.value = NULL;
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
            AstBin* children = malloc(sizeof(AstBin));
            if (!children) errorExit(INTERNAL_ERROR, "Unable to allocate space for Node", 0, NULL);
            node->children = children;
            children->left = NULL;
            children->right = NULL;
            break;
        }

        case AST_BLOCK:
        case AST_PARAMS:
        {
            SLList* list = listInit();
            AstN* children = malloc(sizeof(AstN));
            if (!children) errorExit(INTERNAL_ERROR, "Unable to allocate space for Node", 0, NULL);
            node->children = children;
            children->childrenList = list;
            break;
        }

        case AST_IDENTIFIER:
        case AST_LITERAL:
            node->children = NULL;
            break;

        default:
            errorExit(INTERNAL_ERROR, "Uknown type of AST node", 0, NULL);
    }

    return node;
}

/* -------------------------------------------------------------- */
/* AST STACK FUNCTIONS                                            */
/* -------------------------------------------------------------- */

void assignTypeFromToken(AstNode* node)
{
    switch (node->token.type)
    {
        case INT_LITERAL:
            node->expressionType = TYPE_INT;
            break;
        case FLOAT_LITERAL:
            node->expressionType = TYPE_FLOAT;
            break;
        case STRING_LITERAL:
            node->expressionType = TYPE_STRING;
            break;
        case KW_VAL_NULL:
            node->expressionType = TYPE_NULL;
            break;
        case KW_VAL_FALSE:
        case KW_VAL_TRUE:
            node->expressionType = TYPE_BOOL;
            break;
        default:
            break;
    }
}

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
 * Vrací znak z vrcholu zásobníku prostřednictvím parametru childrenPtr.
 * Tato operace ale prvek z vrcholu zásobníku neodstraňuje.
 * Volání operace Top při prázdném zásobníku je nekorektní a ošetřete ho voláním
 * procedury Stack_Error(SERR_TOP).
 *
 * Pro ověření, zda je zásobník prázdný, použijte dříve definovanou funkci
 * Stack_IsEmpty.
 *
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 * @param childrenPtr Ukazatel na cílovou proměnnou
 */
AstNode* astStackTop(AstStack* stack)
{
    if (astStackIsEmpty(stack)) errorExit(INTERNAL_ERROR, "Nothing on top of stack", 0, NULL);

    return stack->array[stack->topIndex];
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
    if (astStackIsEmpty(stack)) return NULL;
    stack->topIndex--;
    return stack->array[stack->topIndex + 1];
}

/**
 * Vloží znak na vrchol zásobníku. Pokus o vložení prvku do plného zásobníku
 * je nekorektní a ošetřete ho voláním procedury Stack_Error(SERR_PUSH).
 *
 * Pro ověření, zda je zásobník plný, použijte dříve definovanou
 * funkci Stack_IsFull.
 *
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 * @param children Znak k vložení
 */

void astStackPush(AstStack* stack, AstNode* node)
{
    if (astStackIsFull(stack))
        errorExit(INTERNAL_ERROR, "Couldnt push to AST_STACK. Stack is FULL", 0, NULL);
    stack->topIndex++;
    stack->array[stack->topIndex] = node;
}

AstNode* astStackNextOp(AstStack* stack)
{
    if (stack->topIndex < 0) return NULL;

    // Start from the top and go down until you find an operator
    for (int i = stack->topIndex; i >= 0; i--)  // <= změna z i > 0 na i >= 0
    {
        AstNode* node = stack->array[i];
        if (node->type == AST_OPERATOR) return node;
    }

    return NULL;  // no operator found
}

/**
 * Zruší a uvolní dynamicky alokované prostředky struktury.
 * Uvede zásobník do prázdného stavu.
 *
 * @param stack Ukazatel na inicializovanou strukturu zásobníku
 */
void astStackDispose(AstStack* stack)
{
    free(stack->array);
    stack->array = NULL;
    stack->topIndex = -1;
}

/* -------------------------------------------------------------- */
/* Parser Gramatic Functions                                      */
/* -------------------------------------------------------------- */

void parseProgram(Parser* parser)
{
    printf("\n PARSE PROGRAM\n");
    parser->root = parseClassDec(parser);

    printf("\n PARSE PROGRAM END\n");
    parserAdvance(parser);
    if (!parserValidate(parser, EOF_TOKEN))
        errorExit(SYNTAX_ERROR, "Invalid syntax expected EOF", parser->current.line,
                  &parser->current);
}

AstNode* parseClassDec(Parser* parser)
{
    printf("\n PARSE CLASS DEC\n");
    parserAdvance(parser);
    if (!parserValidate(parser, KW_CLASS))
        errorExit(SYNTAX_ERROR, "Invalid syntax expected 'class'", parser->current.line,
                  &parser->current);

    parserAdvance(parser);
    if (!parserValidate(parser, IDENTIFIER))
        errorExit(SYNTAX_ERROR, "Invalid syntax expected identifier", parser->current.line,
                  &parser->current);

    AstNode* node = astCreateNode(AST_CLASS_DEC);
    tokenDeepCopy(&parser->current, &node->token);
    Symbol* symbol = symbolCreate(node->token.value->stringVal, !TYPE_BOOL, SYM_CLASS, 0, 0);
    scopeAddSymbol(parser->symStack->scopes[0], symbol);
    AstBin* children = node->children;
    children->right = parseBlock(parser);
    return node;
}

AstNode* parseBlock(Parser* parser)
{
    printf("\n PARSE BLOCK\n");
    parserAdvance(parser);
    if (!parserValidate(parser, LCURLY))
        errorExit(SYNTAX_ERROR, "Invalid syntax expected '{'", parser->current.line,
                  &parser->current);

    parserAdvance(parser);
    if (!parserValidate(parser, EOL))
        errorExit(SYNTAX_ERROR, "Invalid Syntax expected new line", parser->current.line,
                  &parser->current);

    AstNode* node = astCreateNode(AST_BLOCK);
    parseStList(parser, ((AstN*)node->children)->childrenList);

    printf("\n PARSE BLOCK END PART\n");
    parserAdvance(parser);
    if (!parserValidate(parser, RCURLY))
        errorExit(SYNTAX_ERROR, "Invalid Syntax expected '}' after new line", parser->current.line,
                  &parser->current);

    parserLookAhead(parser);
    if (parser->lookAhead.type != KW_ELSE && parser->lookAhead.type != EOF_TOKEN)
    {
        parserAdvance(parser);
        if (!parserValidate(parser, EOL))
            errorExit(SYNTAX_ERROR, "Invalid Syntax expected new line after '}'",
                      parser->current.line, &parser->current);
    }

    return node;
}

void parseStList(Parser* parser, SLList* list)
{
    printf("\n PARSE STATMENT LIST\n");
    AstNode* node;

    parserLookAhead(parser);
    while (parser->lookAhead.type != RCURLY && parser->lookAhead.type != EOF_TOKEN)
    {
        switch (parser->lookAhead.type)
        {
            case KW_IFJ:
                node = parseIfj(parser);
                listAppend(list, node);
                break;

            case LCURLY:
                node = parseBlock(parser);
                listAppend(list, node);
                break;

            case KW_RETURN:
                node = parseReturn(parser);
                listAppend(list, node);
                break;

            case KW_WHILE:
                node = parseWhile(parser);
                listAppend(list, node);
                break;
            case KW_STATIC:
                node = parseFunDec(parser);
                listAppend(list, node);
                break;

            case KW_IF:
                node = parseIf(parser);
                listAppend(list, node);
                parserLookAhead(parser);
                while (parser->lookAhead.type == KW_ELSE)
                {
                    parserAdvance(parser);
                    parserLookAhead(parser);
                    if (parser->lookAhead.type == KW_IF)
                    {
                        node = parseIfElse(parser);
                        listAppend(list, node);
                        parserLookAhead(parser);
                    }
                    else
                    {
                        node = parseElse(parser);
                        listAppend(list, node);
                        parserLookAhead(parser);
                        break;
                    }
                }
                break;

            case KW_VAR:
                node = parseVarDec(parser);
                listAppend(list, node);
                break;

            case IDENTIFIER:
            case GLOBAL_IDENTIFIER:
                node = parseVarAssign(parser);
                listAppend(list, node);
                break;

            default:
                errorExit(SYNTAX_ERROR, "Invalid syntax, expected statement start",
                          parser->current.line, &parser->current);
                break;
        }
        parserLookAhead(parser);
    }
}

AstNode* parseFunDec(Parser* parser)
{
    printf("\n PARSE FUN DEC\n");

    parserAdvance(parser);
    if (!parserValidate(parser, KW_STATIC))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected 'static'", parser->current.line,
                  &parser->current);

    parserAdvance(parser);
    if (!parserValidate(parser, IDENTIFIER))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected function name", parser->current.line,
                  &parser->current);

    AstNode* node = astCreateNode(AST_FUN_DEC);
    tokenDeepCopy(&parser->current, &node->token);

    Symbol* funSym = symTableStackFindSymbol(parser->symStack, node->token.value->stringVal);

    Symbol* symbol = symbolCreate(node->token.value->stringVal, !TYPE_BOOL, SYM_CLASS, 0, 0);
    AstBin* children = node->children;
    int top = parser->symStack->top;

    parserLookAhead(parser);
    switch (parser->lookAhead.type)
    {
        case LPAR:
            parserAdvance(parser);  // consume LPAR

            parserLookAhead(parser);
            if (parser->lookAhead.type != RPAR)
            {
                children->left = parseParams(parser);
            }
            // AstN* paramsChildren = children->left->children;
            if (funSym)
                if (funSym->numOfParams == ((AstN*)children->left->children)->childrenList->count)
                    errorExit(SEM_REDEF, "Conflicting declaration of function", node->token.line,
                              &node->token);
            scopeAddSymbol(parser->symStack->scopes[top], symbol);

            parserAdvance(parser);
            if (!parserValidate(parser, RPAR))
                errorExit(SYNTAX_ERROR, "Invalid syntax, expected ')'", parser->current.line,
                          &parser->current);

            children->right = parseBlock(parser);
            break;

        case LCURLY:
            children->right = parseBlock(parser);
            break;
        case ASSIGN:
            AstNode* params = astCreateNode(AST_PARAMS);
            children->left = params;

            parserAdvance(parser);  // consume ASSIGN

            parserAdvance(parser);
            if (!parserValidate(parser, LPAR))
                errorExit(SYNTAX_ERROR, "Invalid syntax, expected '('", parser->current.line,
                          &parser->current);

            parserAdvance(parser);
            if (!parserValidate(parser, IDENTIFIER) && !parserValidate(parser, GLOBAL_IDENTIFIER))
                errorExit(SYNTAX_ERROR, "Invalid syntax, expected ID after '('",
                          parser->current.line, &parser->current);

            AstNode* leaf = astCreateNode(AST_IDENTIFIER);
            tokenDeepCopy(&parser->current, &leaf->token);
            // Symbol* funSym = searchSymbolInTable(parser->hashTablbe,
            // leaf->token.value->stringVal); if (funSym)
            //     errorExit(SEM_REDEF, "Redefining parameters", leaf->token.line, &leaf->token);
            //
            Symbol* symbol =
                symbolCreate(leaf->token.value->stringVal, !TYPE_BOOL, SYM_CLASS, 0, 0);
            if (symbol) scopeAddSymbol(parser->symStack->scopes[top], symbol);
            listAppend(((AstN*)params->children)->childrenList, leaf);

            parserAdvance(parser);
            if (!parserValidate(parser, RPAR))
                errorExit(SYNTAX_ERROR, "Invalid syntax, expected ')'", parser->current.line,
                          &parser->current);

            break;

        default:
            errorExit(SYNTAX_ERROR, "Invalid syntax, expected '(' or '=' or '{' after identifier",
                      parser->current.line, &parser->current);
            break;
    }

    return node;
}

// TODO: PREPSAT JE TO UPLNE NA KOKOT NAPSANE
// prepsano lol
AstNode* parseParams(Parser* parser)
{
    printf("\nPARSE PARAMS\n");
    AstNode* node = astCreateNode(AST_PARAMS);
    AstN* children = node->children;
    parserLookAhead(parser);
    while (parser->lookAhead.type != RPAR)
    {
        parserAdvance(parser);
        AstNode* leaf = NULL;

        switch (parser->current.type)
        {
            case IDENTIFIER:
            case GLOBAL_IDENTIFIER:
                leaf = astCreateNode(AST_IDENTIFIER);
                break;

            case INT_LITERAL:
            case STRING_LITERAL:
            case MULTILINE_STRING_LITERAL:
            case FLOAT_LITERAL:
            case KW_VAL_TRUE:
            case KW_VAL_FALSE:
            case KW_VAL_NULL:
                leaf = astCreateNode(AST_LITERAL);
                break;

            default:
                errorExit(SYNTAX_ERROR, "INVALID PARAMETER", parser->current.line,
                          &parser->current);

                break;
        }
        
        if (leaf) {
            tokenDeepCopy(&parser->current, &leaf->token);
            assignTypeFromToken(leaf); 
            listAppend(children->childrenList, leaf);
        }

        parserLookAhead(parser);
        if (parser->lookAhead.type == COMMA) parserAdvance(parser);
    }
    return node;
}

AstNode* parseFunCall(Parser* parser)
{
    printf("\nPARSE FUN CALL\n");
    if (!parserValidate(parser, IDENTIFIER))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected function identifier",
                  parser->current.line, &parser->current);

    Token funcIdentifierToken;   // Potřebuji si někam uložit název funkce
    tokenDeepCopy(&parser->current, &funcIdentifierToken);

    parserAdvance(parser);
    if (!parserValidate(parser, LPAR))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected '(' after identifier",
                  parser->current.line, &parser->current);

    AstNode* node = astCreateNode(AST_FUN_CALL);
    tokenDeepCopy(&funcIdentifierToken, &node->token);
    freeToken(&funcIdentifierToken);

    AstBin* children = node->children;
    children->right = parseParams(parser);

    parserAdvance(parser);
    if (!parserValidate(parser, RPAR))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected ')' after '(' or parameters",
                  parser->current.line, &parser->current);

    parserAdvance(parser);
    if (!parserValidate(parser, EOL))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected 'EOL' after ')'", parser->current.line,
                  &parser->current);

    return node;
}

AstNode* parseIfj(Parser* parser)
{
    printf("\nPARSER IFJ\n");
    parserAdvance(parser);  // consume KW_IFJ

    parserAdvance(parser);
    if (!parserValidate(parser, DOT))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected '.' after 'Ifj'", parser->current.line,
                  &parser->current);

    parserAdvance(parser);
    if (parserValidate(parser, EOL))
    {
        parserAdvance(parser);
    }
    AstNode* node = astCreateNode(AST_IFJ);
    tokenDeepCopy(&parser->current, &node->token);
    AstBin* children = node->children;
    children->right = parseFunCall(parser);
    return node;
}

AstNode* parseVarDec(Parser* parser)
{
    printf("\n PARSE VAR DEC\n");
    parserAdvance(parser);  // consume KW_VAR

    parserAdvance(parser);
    if (!parserValidate(parser, IDENTIFIER) && !parserValidate(parser, GLOBAL_IDENTIFIER))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected id after 'var'", parser->current.line,
                  &parser->current);
    int top = parser->symStack->top;

    AstNode* leaf = astCreateNode(AST_VAR_DEC);
    tokenDeepCopy(&parser->current, &leaf->token);
    Symbol* funSym = symTableStackFindSymbol(parser->symStack, leaf->token.value->stringVal);
    if (funSym) errorExit(SEM_REDEF, "Redefining parameters", leaf->token.line, &leaf->token);

    Symbol* symbol = symbolCreate(leaf->token.value->stringVal, !TYPE_BOOL, SYM_CLASS, 0, 0);
    scopeAddSymbol(parser->symStack->scopes[top], symbol);

    parserAdvance(parser);
    if (!parserValidate(parser, EOL))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected EOL after ID", parser->current.line,
                  &parser->current);

    return leaf;
}

AstNode* parseVarAssign(Parser* parser)
{
    printf("\n PARSE VAR ASSIGN\n");
    parserAdvance(parser);
    AstNode* leaf = astCreateNode(AST_IDENTIFIER);
    tokenDeepCopy(&parser->current, &leaf->token);
    parserAdvance(parser);
    if (!parserValidate(parser, ASSIGN))
        errorExit(SYNTAX_ERROR, "Invalid syntax, expected '=' after ID", parser->current.line,
                  &parser->current);

    parserLookAhead(parser);

    AstNode* node = astCreateNode(AST_VAR_ASSIGN);
    AstBin* children = node->children;
    children->left = leaf;

    switch (parser->lookAhead.type)
    {
        case KW_IFJ:
            children->right = parseIfj(parser);
            break;

        case IDENTIFIER:
            parserAdvance(parser);  // preapare token
            parserLookAhead(parser);
            if (parser->lookAhead.type == LPAR)
            {
                children->right = parseFunCall(parser);
            }
            else
            {
                children->right = parseExp(parser);
            }
            break;

        default:
            parserAdvance(parser);  // preapare token
            children->right = parseExp(parser);
            break;
    }

    return node;
}

AstNode* parseReturn(Parser* parser)
{
    printf("\n PARSE RETURN\n");
    parserAdvance(parser);  // consume KW_RETURN

    parserAdvance(parser);  // preapare TOKEN
    AstNode* node = astCreateNode(AST_RETURN);
    AstBin* children = node->children;
    children->right = parseExp(parser);
    return node;
}

AstNode* parseIf(Parser* parser)
{
    printf("\n PARSE IF\n");
    parserAdvance(parser);  // consume KW_IF

    parserAdvance(parser);  // preapare TOKEN
    AstNode* node = astCreateNode(AST_IF_STMT);
    AstBin* children = node->children;
    children->left = parseExp(parser);
    children->right = parseBlock(parser);
    return node;
}

AstNode* parseWhile(Parser* parser)
{
    printf("\n PARSE WHILE\n");
    parserAdvance(parser);  // consume KW_WHILE

    parserAdvance(parser);  // preapare TOKEN
    AstNode* node = astCreateNode(AST_WHILE);
    AstBin* children = node->children;
    children->left = parseExp(parser);
    children->right = parseBlock(parser);
    return node;
}

AstNode* parseIfElse(Parser* parser)
{
    printf("\n PARSE IF ELSE\n");
    parserAdvance(parser);  // consume KW_IF

    AstNode* node = astCreateNode(AST_IF_STMT);
    AstBin* children = node->children;
    children->left = parseExp(parser);
    children->right = parseBlock(parser);
    return node;
}
AstNode* parseElse(Parser* parser)
{
    printf("\n PARSE ELSE\n");
    parserAdvance(parser);  // consume KW_ELSE

    AstNode* node = astCreateNode(AST_ELSE_STMT);
    AstBin* children = node->children;
    children->right = parseBlock(parser);
    return node;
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
    /*        id  is   T   (   )   *   /   +   -   <  <=   >  >=  ==  !=  &&  ||   !   $ */
    /* id */ {+0, -1, +0, +0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +0, +1},
    /* is */ {+0, +0, -1, +0, -1, +0, +0, +0, +0, +0, +0, +0, +0, +1, +1, +1, +1, +0, +1},
    /*TYPE*/ {+0, +0, +0, +0, -1, +0, +0, +0, +0, +0, +0, +0, +0, -1, -1, -1, -1, +0, +1},
    /* (  */ {-1, -1, +0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +1},
    /* )  */ {+0, +1, +0, +0, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, -1, +1},
    /* *  */ {-1, -1, +0, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, -1, +1},
    /* /  */ {-1, -1, +0, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, -1, +1},
    /* +  */ {-1, -1, +0, -1, -1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, -1, +1},
    /* -  */ {-1, -1, +0, -1, -1, -1, -1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, -1, +1},
    /* <  */ {-1, -1, +0, -1, -1, -1, -1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, -1, +1},
    /* <= */ {-1, -1, +0, -1, -1, -1, -1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, -1, +1},
    /* >  */ {-1, -1, +0, -1, -1, -1, -1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, -1, +1},
    /* >= */ {-1, -1, +0, -1, -1, -1, -1, -1, -1, +1, +1, +1, +1, +1, +1, +1, +1, -1, +1},
    /* == */ {-1, -1, +0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +1, +1, +1, +1, -1, +1},
    /* != */ {-1, -1, +0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +1, +1, +1, +1, -1, +1},
    /* && */ {-1, -1, +0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +1, +1, -1, +1},
    /* || */ {-1, -1, +0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +1, -1, +1},
    /* NOT*/ {-1, -1, +0, -1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1, +1},
    /* $  */ {-1, -1, -1, -1, +1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, +1}};
;

PrecedenceSymbol getPrecedenceSymbol(TokenType tokenType)
{
    switch (tokenType)
    {
        case IDENTIFIER:
        case GLOBAL_IDENTIFIER:
        case INT_LITERAL:
        case FLOAT_LITERAL:
        case STRING_LITERAL:
        case MULTILINE_STRING_LITERAL:
        case KW_VAL_NULL:
            return PREC_ID;

        case KW_TYPE_NUM:
        case KW_TYPE_NULL:
        case KW_TYPE_BOOL:
        case KW_TYPE_STRING:
            return PREC_TYPE;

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
        case LOGICAL_AND:
            return PREC_AND;
        case LOGICAL_OR:
            return PREC_OR;

        case LOGICAL_NOT:
            return PREC_NOT;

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
    if (astStackIsEmpty(stack)) errorExit(SYNTAX_ERROR, "Invalid expression", 0, NULL);
    AstNode* right = astStackPop(stack);
    if (!right) errorExit(SYNTAX_ERROR, "Reduce: Missing right operand", 0, NULL);

    if (astStackIsEmpty(stack)) errorExit(SYNTAX_ERROR, "Invalid expression", 0, NULL);
    AstNode* op = astStackPop(stack);
    if (!op) errorExit(SYNTAX_ERROR, "Reduce: Missing operator", 0, NULL);

    if (astStackIsEmpty(stack)) errorExit(SYNTAX_ERROR, "Invalid expression", 0, NULL);
    AstNode* left = astStackPop(stack);
    if (!left) errorExit(SYNTAX_ERROR, "Reduce: Missing left operand", 0, NULL);

    AstBin* binchildren = (AstBin*)op->children;
    binchildren->left = left;
    binchildren->right = right;

    return op;
}

AstNode* reduceNot(AstStack* stack)
{
    if (astStackIsEmpty(stack)) errorExit(SYNTAX_ERROR, "Invalid expression", 0, NULL);
    AstNode* right = astStackPop(stack);
    if (!right) errorExit(SYNTAX_ERROR, "Reduce: Missing right operand", 0, NULL);

    if (astStackIsEmpty(stack)) errorExit(SYNTAX_ERROR, "Invalid expression", 0, NULL);
    AstNode* op = astStackPop(stack);
    if (!op) errorExit(SYNTAX_ERROR, "Reduce: Missing NOT operator", 0, NULL);

    AstBin* binchildren = (AstBin*)op->children;
    op->type = AST_EXPRESSION;
    binchildren->right = right;

    return op;
}

AstNode* reducePar(AstStack* stack)
{
    if (astStackIsEmpty(stack)) errorExit(SYNTAX_ERROR, "Invalid expression", 0, NULL);
    AstNode* expr = astStackPop(stack);
    if (!expr) errorExit(SYNTAX_ERROR, "Reduce: Missing expression inside parentheses", 0, NULL);

    if (astStackIsEmpty(stack)) errorExit(SYNTAX_ERROR, "Invalid expression", 0, NULL);
    AstNode* lParNode = astStackPop(stack);
    if (!lParNode) errorExit(SYNTAX_ERROR, "Reduce: Missing right operand", 0, NULL);

    astDispose(lParNode);
    return expr;
}
AstNode* createNodeFromToken(Token* t)
{
    AstNode* node;
    switch (t->type)
    {
        case IDENTIFIER:
        case GLOBAL_IDENTIFIER:
            node = astCreateNode(AST_IDENTIFIER);
            break;

        case KW_TYPE_BOOL:
        case KW_TYPE_NULL:
        case KW_TYPE_NUM:
        case KW_TYPE_STRING:
            node = astCreateNode(AST_TYPE);
            break;

        case INT_LITERAL:
        case FLOAT_LITERAL:
        case STRING_LITERAL:
        case MULTILINE_STRING_LITERAL:
        case KW_VAL_NULL:
            node = astCreateNode(AST_LITERAL);
            break;

        default:
            node = astCreateNode(AST_OPERATOR);
            break;
    }
    tokenDeepCopy(t, &node->token);
    assignTypeFromToken(node);
    return node;
}

AstNode* parseExp(Parser* parser)
{
    printf("\nPARSE EXPRESSION\n");

    AstStack stack;
    astStackInit(&stack, ASTSTACK_MAX);
    if (!stack.array) return NULL;

    parserLookAhead(parser);
    while (parser->lookAhead.type != LCURLY && parser->current.type != EOL)
    {
        AstNode* top = astStackIsEmpty(&stack) ? NULL : astStackNextOp(&stack);
        int currentIdx = getPrecedenceSymbol(parser->current.type);
        int stackIdx = top ? getPrecedenceSymbol(top->token.type) : PREC_END;
        int action = PRECEDENCE_TABLE[stackIdx][currentIdx];

        printf("\nGET PRECEDENCE SYMBOL\n");
        if (top) printToken(&top->token);
        printToken(&parser->current);
        printf("\n%d, %d, %d\n", stackIdx, currentIdx, action);

        AstNode* node = createNodeFromToken(&parser->current);

        if (action == -1)
        {
            printf("\nPUSH\n");
            printToken(&node->token);
            astStackPush(&stack, node);
        }
        else if (action == 1)
        {
            AstNode* reduced;
            if (top->token.type == LPAR)
            {
                astDispose(node);
                reduced = reducePar(&stack);
                if (!reduced) errorExit(SEM_TYPE, "Invalid expression", parser->current.line, NULL);
                astStackPush(&stack, reduced);
            }
            else if (top->token.type == LOGICAL_NOT)
            {
                reduced = reduceNot(&stack);
                if (!reduced) errorExit(SEM_TYPE, "Invalid expression", parser->current.line, NULL);
                astStackPush(&stack, reduced);
                continue;
            }
            else
            {
                reduced = reduceExpression(&stack);
                if (!reduced) errorExit(SEM_TYPE, "Invalid expression", parser->current.line, NULL);
                astStackPush(&stack, reduced);
                continue;
            }
        }
        else
        {
            errorExit(SYNTAX_ERROR, "Invalid token in expression", parser->current.line,
                      &parser->current);
        }
        parserAdvance(parser);
        parserLookAhead(parser);
    }
    while (stack.topIndex > 0)
    {
        printf("\nREDUCE\n");
        AstNode* reduced;
        AstNode* top = astStackNextOp(&stack);

        if (top->token.type == LPAR)
            reduced = reducePar(&stack);
        else if (top->token.type == LOGICAL_NOT)
            reduced = reduceNot(&stack);
        else
            reduced = reduceExpression(&stack);

        if (!reduced) errorExit(SEM_TYPE, "Invalid expression", parser->current.line, NULL);
        astStackPush(&stack, reduced);
    }
    AstNode* expression = NULL;

    if (!astStackIsEmpty(&stack))
        expression = astStackPop(&stack);
    else
        expression = createNodeFromToken(&parser->current);

    if (!astStackIsEmpty(&stack))
    {
        expression = astStackPop(&stack);
        errorExit(SYNTAX_ERROR, "Invalid syntax", expression->token.line, &expression->token);
    }

    astStackDispose(&stack);
    printf("\nEND ---------------- PARSE EXPRESSION\n");

    return expression;
}