/**
 * @file semantic.c
 * @author ...
 * @brief Semantic analysis for expressions and functions
 * @version 0.1
 * @date 2025-11-14
 */

#include "semantic.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "error.h"
#include "symtable.h"

// =============================================
//  HELPER FUNKCE PRO SEMANTIKU – NEPATŘÍ DO SYMTABLE
// =============================================

Symbol* findFunctionExact(SymTableStack* stack, const char* base, int argc)
{
    // sestavíme jméno:   name$argc
    char buff[256];
    snprintf(buff, sizeof(buff), "%s$%d", base, argc);

    return symTableStackFindSymbol(stack, buff);
}

Symbol* findFunctionAnyArity(SymTableStack* stack, const char* base)
{
    Scope* global = stack->scopes[0];

    for (int i = 0; i < global->size; i++)
    {
        Symbol* s = global->symbols[i];
        if (!s || s == TOMBSTONE) continue;

        if (s->kind == SYM_FUNC || s->kind == SYM_GET || s->kind == SYM_SET)
        {
            // všechny funkce mají uniqueName typu name$argc
            const char* dollar = strchr(s->name, '$');
            if (!dollar) continue;

            size_t len = dollar - s->name;
            if (strncmp(s->name, base, len) == 0 && base[len] == '\0') return s;
        }
    }

    return NULL;
}

Symbol* findGetter(SymTableStack* stack, const char* base)
{
    Scope* global = stack->scopes[0];

    // Vytvoříme očekávané jméno:   base + "$get"
    char expected[256];
    snprintf(expected, sizeof(expected), "%s$get", base);

    for (int i = 0; i < global->size; i++)
    {
        Symbol* s = global->symbols[i];
        if (!s || s == TOMBSTONE) continue;

        if (s->kind == SYM_GET && strcmp(s->name, expected) == 0) return s;
    }

    return NULL;
}

Symbol* findSetter(SymTableStack* stack, const char* base)
{
    Scope* global = stack->scopes[0];

    // Vytvoříme očekávané jméno:   base + "$get"
    char expected[256];
    snprintf(expected, sizeof(expected), "%s$get", base);

    for (int i = 0; i < global->size; i++)
    {
        Symbol* s = global->symbols[i];
        if (!s || s == TOMBSTONE) continue;

        if (s->kind == SYM_GET && strcmp(s->name, expected) == 0) return s;
    }

    return NULL;
}

/* --------------------------------------------------------- */
/*  ZÁKLADNÍ POMOCNÉ FUNKCE PRO OPERÁTORY                    */
/* --------------------------------------------------------- */

bool multiplication(AstNode* left, AstNode* right)
{
    if (left->expressionType & TYPE_STRING)
    {
        // "string * int"
        return (right->expressionType & (TYPE_INT | TYPE_UNKNOWN)) != 0;
    }
    if (left->expressionType & (TYPE_INT | TYPE_FLOAT))
    {
        return (right->expressionType & (TYPE_INT | TYPE_FLOAT | TYPE_UNKNOWN)) != 0;
    }

    if (left->expressionType & TYPE_UNKNOWN)
    {
        return (right->expressionType & (TYPE_INT | TYPE_FLOAT | TYPE_UNKNOWN)) != 0;
    }
    return false;
}

bool division(AstNode* left, AstNode* right)
{
    if (left->expressionType & (TYPE_FLOAT | TYPE_INT))
    {
        return (right->expressionType & (TYPE_INT | TYPE_FLOAT | TYPE_UNKNOWN)) != 0;
    }
    if (left->expressionType & TYPE_UNKNOWN)
    {
        return (right->expressionType & (TYPE_INT | TYPE_FLOAT | TYPE_UNKNOWN)) != 0;
    }
    return false;
}

bool addition(AstNode* left, AstNode* right)
{
    if (left->expressionType & TYPE_STRING)
    {
        // string + string
        return (right->expressionType & (TYPE_STRING | TYPE_UNKNOWN)) != 0;
    }
    if (left->expressionType & (TYPE_INT | TYPE_FLOAT))
    {
        return (right->expressionType & (TYPE_INT | TYPE_FLOAT | TYPE_UNKNOWN)) != 0;
    }
    if (left->expressionType & TYPE_UNKNOWN)
    {
        return (right->expressionType & (TYPE_INT | TYPE_FLOAT | TYPE_STRING | TYPE_UNKNOWN)) != 0;
    }
    return false;
}

bool substraction(AstNode* left, AstNode* right)
{
    if (left->expressionType & (TYPE_INT | TYPE_FLOAT))
    {
        return (right->expressionType & (TYPE_INT | TYPE_FLOAT | TYPE_UNKNOWN)) != 0;
    }
    if (left->expressionType & TYPE_UNKNOWN)
    {
        return (right->expressionType & (TYPE_INT | TYPE_FLOAT | TYPE_UNKNOWN)) != 0;
    }
    return false;
}

/**
 * Původní jednoduchá funkce – můžeš ji případně používat
 * nebo ji nechat jen jako "wrapper".
 */
bool checkTypes(AstNode* left, AstNode* op, AstNode* right)
{
    switch (op->token.type)
    {
        case MULTIPLY:
            return multiplication(left, right);
        case DIVIDE:
            return division(left, right);
        case PLUS:
            return addition(left, right);
        case MINUS:
            return substraction(left, right);

        case IS_EQUAL:
        case IS_BIGGER:
        case IS_BIGGER_OR_EQUAL:
        case IS_NOT_EQUAL:
        case IS_SMALLER:
        case IS_SMALLER_OR_EQUAL:
            // pro jednoduchost povoleno, konkrétní typy kontroluje checkBinaryTypes
            return true;

        default:
            break;
    }
    return true;
}

/**
 * Jednoduché "srovnání typů" – můžeš si ho volat kde chceš.
 * Zatím jen helper, aby existovalo tělo pro deklaraci.
 */
void assignTypes(AstNode* left, AstNode* right)
{
    if (!left || !right) return;

    // Pokud je jeden operand unknown, převezme typ druhého.
    if (left->expressionType == TYPE_UNKNOWN && right->expressionType != TYPE_UNKNOWN)
    {
        left->expressionType = right->expressionType;
    }
    else if (right->expressionType == TYPE_UNKNOWN && left->expressionType != TYPE_UNKNOWN)
    {
        right->expressionType = left->expressionType;
    }
}

/* --------------------------------------------------------- */
/*  ROZŠÍŘENÁ TYPOVÁ KONTROLA PRO VÝRAZY                     */
/* --------------------------------------------------------- */

bool checkBinaryTypes(AstNode* left, AstNode* op, AstNode* right)
{
    switch (op->token.type)
    {
        case MULTIPLY:
            return multiplication(left, right);

        case DIVIDE:
            return division(left, right);

        case PLUS:
            return addition(left, right);

        case MINUS:
            return substraction(left, right);

        case IS_EQUAL:
        case IS_NOT_EQUAL:
            return true;

        case IS_BIGGER:
        case IS_BIGGER_OR_EQUAL:
        case IS_SMALLER:
        case IS_SMALLER_OR_EQUAL:
            return (left->expressionType & (TYPE_INT | TYPE_FLOAT | TYPE_UNKNOWN)) &&
                   (right->expressionType & (TYPE_INT | TYPE_FLOAT | TYPE_UNKNOWN));

        case LOGICAL_AND:
        case LOGICAL_OR:
            return (left->expressionType & TYPE_BOOL) && (right->expressionType & TYPE_BOOL);

        case KW_IS:
            return true;

        default:
            return false;
    }
}

ExprType getBinaryResultType(AstNode* left, AstNode* op, AstNode* right)
{
    switch (op->token.type)
    {
        case MULTIPLY:
        case DIVIDE:
        case PLUS:
        case MINUS:
            if (left->expressionType & TYPE_FLOAT && right->expressionType & TYPE_FLOAT)
                return TYPE_FLOAT;
            if (left->expressionType & TYPE_INT && right->expressionType & TYPE_INT)
                return TYPE_INT;
            if (left->expressionType & TYPE_STRING && right->expressionType & TYPE_INT)
                return TYPE_STRING;
            if (left->expressionType & TYPE_NULL &&
                right->expressionType & (TYPE_NULL | TYPE_FLOAT | TYPE_INT))
                return TYPE_STRING;

            return TYPE_UNKNOWN;

        case IS_EQUAL:
        case IS_NOT_EQUAL:
        case IS_BIGGER:
        case IS_BIGGER_OR_EQUAL:
        case IS_SMALLER:
        case IS_SMALLER_OR_EQUAL:
        case LOGICAL_AND:
        case LOGICAL_OR:
        case KW_IS:
            return TYPE_BOOL;

        default:
            return TYPE_UNKNOWN;
    }
}

/* --------------------------------------------------------- */
/*  ZÁKLADNÍ SEMANTIKA VÝRAZU                               */
/* --------------------------------------------------------- */

/**
 * @brief Provede základní typovou kontrolu výrazu.
 *
 * Rekurzivně prochází AST_EXPRESSION a:
 *  - ověří, že operandy mají kompatibilní typy
 *  - nastaví expressionType u uzlů
 *
 * Funkce zatím neřeší funkční volání, gettery/settery ani proměnné
 * v symtable – to můžeš doplnit později.
 */
void semanticExpression(AstNode* node)
{
    if (!node) return;

    switch (node->type)
    {
        case AST_LITERAL:
        case AST_IDENTIFIER:
            return;

        case AST_EXPRESSION:
        {
            AstBin* ch = (AstBin*)node->children;
            AstNode* left = ch->left;
            AstNode* right = ch->right;

            // unary NOT
            if (node->token.type == LOGICAL_NOT)
            {
                semanticExpression(right);
                if (!(right->expressionType & TYPE_BOOL) && right->expressionType != TYPE_UNKNOWN)
                {
                    errorExit(SEM_TYPE, "Operand of '!' must be boolean", node->token.line,
                              &node->token);
                }
                node->expressionType = TYPE_BOOL;
                return;
            }

            semanticExpression(left);
            semanticExpression(right);

            if (!checkBinaryTypes(left, node, right))
            {
                errorExit(SEM_TYPE, "Type mismatch in expression", node->token.line, &node->token);
            }

            node->expressionType = getBinaryResultType(left, node, right);
            return;
        }

        case AST_FUN_CALL:
            // Zatím neřešíme návratový typ – ponecháme UNKNOWN.
            // Později můžeš doplnit lookup v symtable.
            node->expressionType = TYPE_UNKNOWN;
            return;

        default:
            // ostatní uzly sem nepatří, nebo nemají vlastní typovou logiku
            return;
    }
}

/* --------------------------------------------------------- */
/*  ZÁKLADNÍ SEMANTIKA PŘIŘAZENÍ                            */
/* --------------------------------------------------------- */

/**
 * @brief Semantika pro přiřazení.
 *
 * Zatím:
 *  - spočítá typ pravé strany
 *  - zkusí přenést typ na levou stranu
 *  - neřeší symtable ani setter/getter
 *
 * Později můžeš napojit na SymTableStack a rozlišovat proměnné vs setter.
 */
void semanticAssignment(AstNode* node)
{
    if (!node) return;

    AstBin* ch = (AstBin*)node->children;
    AstNode* left = ch->left;
    AstNode* right = ch->right;

    // Vyhodnotíme typ pravé strany
    semanticExpression(right);

    // Jednoduchá typová kontrola – pokud jsou oba známé a různé, je to chyba
    if (left->expressionType != TYPE_UNKNOWN && right->expressionType != TYPE_UNKNOWN &&
        left->expressionType != right->expressionType)
    {
        errorExit(SEM_TYPE, "Invalid assignment: incompatible types", left->token.line,
                  &left->token);
    }

    // Zkopírujeme typ z pravé strany, pokud levá strana neznámá
    if (left->expressionType == TYPE_UNKNOWN)
    {
        left->expressionType = right->expressionType;
    }
}

/* --------------------------------------------------------- */
/*  CHECK-LATER & KONTROLA FUNKCÍ                           */
/* --------------------------------------------------------- */

/**
 * @brief Zkontroluje, že v globálním scope nejsou nedefinované funkce.
 *
 * Předpoklad: všechny funkce/gettery/settery mají:
 *  - kind = SYM_FUNC / SYM_GET / SYM_SET
 *  - flag `declared` nastavený na true při definici
 *
 * Pokud narazí na funkci s declared == false, vyhodí SEM_UNDEF.
 */
bool checkFunDec(Scope* globalScope)
{
    if (!globalScope) return true;

    for (int i = 0; i < globalScope->size; ++i)
    {
        Symbol* sym = globalScope->symbols[i];
        if (!sym || sym == TOMBSTONE) continue;

        if ((sym->kind == SYM_FUNC || sym->kind == SYM_GET || sym->kind == SYM_SET) &&
            !sym->declared)
        {
            errorExit(SEM_UNDEF, "Function/getter/setter declared but not defined", 0, NULL);
        }
    }

    return true;
}

/**
 * @brief Placeholder pro řešení "resolve later" přes SLList.
 *
 * Parser má v Parser::resolveLater seznam uzlů, které chceš dořešit
 * až po prvním průchodu. Dokud to nemáš hotové, je bezpečné mít
 * tuhle funkci prázdnou – nic nerozbije.
 */
void parserResolveLater(SLList list)
{
    (void)list;
    // TODO: až budeš mít napojený resolveLater, můžeš tady:
    //  - projít list
    //  - pro každý uzel zavolat např. semanticExpression / resolveFunctionCall atd.
}

/* --------------------------------------------------------- */
/*  STUBY PRO FUNKCE, KTERÉ MŮŽE DEKLAROVAT semantic.h      */
/* --------------------------------------------------------- */

/**
 * @brief Stub pro volání funkce – zatím jen nastaví TYPE_UNKNOWN.
 *
 * Pokud máš v semantic.h deklaraci `void resolveFunctionCall(AstNode*);`,
 * tohle ji uspokojí a nebude ti hlásit implicit declaration.
 */
void resolveFunctionCall(AstNode* call)
{
    if (!call) return;
    call->expressionType = TYPE_UNKNOWN;
}

/**
 * @brief Stub pro případnou specializovanou "is" semantiku.
 *
 * Pokud ji nepotřebuješ, klidně ji nikdy nevolej.
 */
void semanticIsExpression(AstNode* node)
{
    if (!node) return;
    // 'is' má vždy boolean výsledek
    node->expressionType = TYPE_BOOL;
}

/**
 * @brief Stub pro hromadné řešení "check later".
 *
 * Pokud někde používáš vlastní seznam (mimo SLList),
 * můžeš si jeho zpracování dát sem. Zatím prázdné.
 */
void semanticResolveCheckLater(SLList* checkLaterList, SymTableStack* stack)
{
    ListItem* callItem = checkLaterList->firstItem;

    while (callItem)
    {
        AstNode* call = callItem->item;
        const char* name = call->token.value->stringVal;

        // printf("[DEBUG] Resolving call to '%s'\n", name);

        // --------------------------
        // Get argument count
        // --------------------------
        AstNode* paramsNode = ((AstBin*)call->children)->right;
        int argc = 0;
        if (paramsNode && paramsNode->type == AST_PARAMS)
            argc = ((AstN*)paramsNode->children)->childrenList->count;

        // printf("[DEBUG]  argc = %d\n", argc);

        // =====================================================================
        // 1) Exact function name$argc
        // =====================================================================
        Symbol* exact = findFunctionExact(stack, name, argc);
        if (exact)
        {
            // printf("[DEBUG]  -> Found exact match '%s'\n", exact->name);

            // type-check arguments
            ListItem* argItem = ((AstN*)paramsNode->children)->childrenList->firstItem;

            for (int i = 0; i < argc; i++)
            {
                AstNode* arg = argItem->item;
                semanticExpression(arg);  // compute arg type

                ExprType expected = exact->paramTypes[i];
                ExprType got = arg->expressionType;

                // printf("[DEBUG]    arg %d: got=%d expected=%d\n", i, got, expected);

                if ((expected & got) == 0 && expected != TYPE_UNKNOWN)
                {
                    errorExit(SEM_ARG, "Invalid argument type for function", arg->token.line,
                              &arg->token);
                }
                argItem = argItem->next;
            }

            call->expressionType = exact->expressionType;

            callItem = callItem->next;
            continue;
        }

        // =====================================================================
        // 2) Getter?
        // =====================================================================
        Symbol* getter = findGetter(stack, name);
        if (getter)
        {
            // printf("[DEBUG]  -> Found getter '%s'\n", getter->name);

            if (argc != 0)
                errorExit(SEM_ARG, "Getter cannot take arguments", call->token.line, &call->token);

            call->expressionType = getter->expressionType;

            callItem = callItem->next;
            continue;
        }

        // =====================================================================
        // 3) Setter?
        // =====================================================================
        Symbol* setter = findSetter(stack, name);
        if (setter)
        {
            // printf("[DEBUG]  -> Found setter '%s', but cannot be called\n", setter->name);

            errorExit(SEM_TYPE, "Setter cannot be called as a function", call->token.line,
                      &call->token);
        }

        // =====================================================================
        // 4) Wrong arity? (another overload exists)
        // =====================================================================
        Symbol* overload = findFunctionAnyArity(stack, name);
        if (overload)
        {
            // printf("[DEBUG]  -> Found overload with different arity '%s'\n", overload->name);

            errorExit(SEM_ARG, "Wrong number of arguments", call->token.line, &call->token);
        }

        // =====================================================================
        // 5) No match at all → undefined function
        // =====================================================================
        // printf("[DEBUG]  -> Function '%s' not defined\n", name);

        errorExit(SEM_UNDEF, "Call to undefined function", call->token.line, &call->token);
    }
}
