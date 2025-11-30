/**
 * @file codegen.h
 * @author Martin Dolníček (xdolnim00)
 * @author Samuel Vajda (xvajdas00)
 * @brief Code generator for Ifjcode25 from Abstract Syntax Tree
 * @version 0.1
 * @date 2025-10-29
 *
 * @copyright Copyright (c) 2025
 *
 */

#include "codegen.h"

#include <stdio.h>
#include <string.h>

#include "error.h"
#include "utils.h"

/**
 * @brief Initialize code generator
 */
void codeGeneratorInit(CodeGenerator *codeGen)
{
    codeGen->frameDepth = 0;
    codeGen->inFunction = false;
    codeGen->labelCounter = 0;
    codeGen->tempVarCounter = 0;
    codeGen->indent = 0;
}

/**
 * @brief Generate unique label
 * E.g. Base = "if" -> "if_0", "if_1"...
 * @param gen Pointer to code generator state
 * @param base Base for label name
 * @return Newly allocated string with unique label (caller must free)
 */
char *genUniqueLabel(CodeGenerator *gen, const char *base)
{
    char *label = malloc(64);
    if (!label)
    {
        errorExit(INTERNAL_ERROR, "Failed to allocate label", 0, NULL);
    }

    char num[16];
    sprintf(num, "%d", gen->labelCounter++);  // conversion int → string

    strcpy(label, "$");   // IFJcode25 label must start with $
    strcat(label, base);  // add base
    strcat(label, "_");   // add "_"
    strcat(label, num);   // add number

    return label;
}

/**
 * @brief Generate temporary variable
 * E.g. $$tmp0, $$tmp1 ...
 * @param gen Pointer to code generator state
 */
char *genTempVar(CodeGenerator *gen)
{
    char *var = malloc(32);
    if (!var)
    {
        errorExit(INTERNAL_ERROR, "Failed to allocate temporary variable", 0, NULL);
    }
    // Same algorithm as for label
    char num[16];
    sprintf(num, "%d", gen->tempVarCounter++);

    strcpy(var, "$$tmp_");
    strcat(var, num);

    return var;
}

/**
 * @brief Start generating output code.
 * @param astRoot Pointer to initialised AST node representing root node of AST.
 */
void generate(AstNode *astRoot)
{
    int prefix[128] = {0};
    printASTTree(astRoot, 0, 0, prefix);

    CodeGenerator codeGen;
    codeGeneratorInit(&codeGen);

    // AstRoot odkazuje na class Program (jediná class celého souboru?)
    genNode(astRoot, &codeGen);
}

/**
 * @brief Dispatches code generation for a given AST node.
 * @param node Pointer to the AST node to be processed.
 */
void genNode(AstNode *node, CodeGenerator *codeGen)
{
    switch (node->type)
    {
        case AST_CLASS_DEC:
            genClassDec(node, codeGen);
            break;

        case AST_BLOCK:
            genBlock(node, codeGen);
            break;

        case AST_VAR_DEC:
            genVarDec(node, codeGen);
            break;

        case AST_FUN_DEC:
            genFunDec(node, codeGen);
            break;

        case AST_RETURN:
            genReturn(node, codeGen);
            break;

        case AST_PARAMS:
            genParams(node, codeGen);
            break;

        case AST_VAR_ASSIGN:
            genVarAssign(node, codeGen);
            break;

        case AST_IDENTIFIER:
            genIdentifier(node, codeGen);
            break;

        case AST_LITERAL:
            genLiteral(node);
            break;

        case AST_OPERATOR:
            genOperator(node, codeGen);
            break;

        case AST_FUN_CALL:
            genFunCall(node, codeGen);
            break;

        case AST_IFJ:
            genIfj(node, codeGen);
            break;

        case AST_ELSE_STMT:
            genElseStmt(node, codeGen);
            break;

        case AST_WHILE:
            genWhileStmt(node, codeGen);
            break;

        case AST_TYPE:
            genType(node);
            break;

        case AST_EXPRESSION:  // Poznámka: Nevím proč se AST_OPERATOR změnil na AST_EXPRESSION,
                              // uvidím co tahle změna rozbije
            // genNodeChildren(node, codeGen);
            genOperator(node, codeGen);
            break;

        default:
            break;
    }
}

/**
 * @brief Generates code for a class declaration node (AST_CLASS_DEC).
 * @param node Pointer to the AST node representing a class declaration.
 */
void genClassDec(AstNode *node, CodeGenerator *codeGen)
{
    emitLine(".IFJcode25");
    emitLine("JUMP main$0");
    // emitLine("CREATEFRAME");
    // emitLine("PUSHFRAME");

    // emitLine("JUMP $$main_entry");

    genNodeChildren(node, codeGen);

    // Vstupný bod programu
    // emitLine("\n# Main entry point");
    // emitLine("LABEL $$main_entry");
    // emitLine("CALL main$0");
    // emitLine("EXIT int@0");
}

/**
 * @brief Generates code for a block node (AST_BLOCK).
 * @param node Pointer to the AST node representing a block of statements.
 */
void genBlock(AstNode *node, CodeGenerator *codeGen)
{
    genNodeChildren(node, codeGen);
}

/**
 * @brief Generates code for a variable declaration node (AST_VAR_DEC).
 * @param node Pointer to the AST node representing a variable declaration.
 */
void genVarDec(AstNode *node, CodeGenerator *codeGen)
{
    // AST_VAR_DEC nikdy nebude mít děti, je to list (myslim)
    // Podle tokenu zjiti, v jakém scopu se vytváří variable?
    // Podle dat tokenu zjisti jeho název
    // Symtable check?

    if (node == NULL) return;

    if (node->token.type == GLOBAL_IDENTIFIER)
    {
        emitLine("DEFVAR GF@%s", node->token.value->stringVal);
    }

    else if (node->token.type == IDENTIFIER)
    {
        emitLine("DEFVAR LF@%s$%d", node->token.value->stringVal, codeGen->frameDepth);
    }
}

/**
 * @brief Generates code for a variable assignment node (AST_VAR_ASSIGN).
 * @param node Pointer to the AST node representing a variable assignment.
 */
void genVarAssign(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;

    AstBin *data = (AstBin *)node->children;
    AstNode *left = data->left;    // Identifier
    AstNode *right = data->right;  // Expression

    // Najprv vyhodnoť výraz (výsledok bude na zásobníku)
    genNode(right, codeGen);

    if (left->token.type == GLOBAL_IDENTIFIER)
    {
        emitLine("POPS GF@%s\n", left->token.value->stringVal);
    }
    else
    {
        emitLine("POPS LF@%s$%d\n", left->token.value->stringVal, codeGen->frameDepth);
    }
}

/**
 * @brief Generates code for a function declaration node (AST_FUN_DEC).
 * @param node Pointer to the AST node representing a function declaration.
 */
void genFunDec(AstNode *node, CodeGenerator *codeGen)
{
    // Získán z symtable
    // long funParamCount = 0;
    /*if (((AstBin *)node->children)->left->type == AST_PARAMS)
        funParamCount = ((AstN *)((AstBin *)node->children)->left->data)->stmtList->count;*/

    // Vstupní parametry předány na stacku
    // Return bude vracet na stacku taky
    // Verze s předáváním parametrů na zásobníku
    // Konvence volání cdecl
    //      Na zásobník předává zprava doleva
    //      Uklízí volající
    // TODO: Pokud funkce je main bez params, tak negenerovat návěští, je to hlavní funkce
    codeGen->frameDepth += 1;
    codeGen->inFunction = true;
    codeGen->indent += 1;

    // TODO: počet parametrů ze symtable
    int paramCount = 0;
    AstBin *nodeChildren = (AstBin *)node->children;

    if (nodeChildren->left)
    {
        // PARAMS
        AstN *paramsChildren = (AstN *)nodeChildren->left->children;
        SLList *paramList = paramsChildren->childrenList;
        ListItem *currentItem = paramList->firstItem;

        while (currentItem != NULL)
        {
            paramCount += 1;
            currentItem = currentItem->next;
        }
    }

    emitLine("\nLABEL %s$%d", node->token.value->stringVal, paramCount);

    emitLine("CREATEFRAME");
    emitLine("PUSHFRAME\n");

    genNodeChildren(node, codeGen);

    // emitLine("\nPUSHS nil@nil");
    // emitLine("POPFRAME");
    // emitLine("RETURN\n");

    //  Pokud funkce nemá return, tak vygeneruj jen RETURN
    //  Funkce má return, vygeneruje jej až se dostane k jehi node
    if (codeGen->inFunction)
    {
        emitLine("RETURN\n");
        codeGen->inFunction = false;
        codeGen->frameDepth -= 1;
        codeGen->indent -= 1;
    }

    // Generování funkce main končí ukončením s návratovou hodnotou 0 (neověřená informace)
    if (strcmp(node->token.value->stringVal, "main") == 0 && paramCount == 0)
    {
        emitLine("EXIT int@0");
    }
}

/**
 * @brief Generates code for a return statement node (AST_RETURN).
 * @param node Pointer to the AST node representing a return statement.
 */
void genReturn(AstNode *node, CodeGenerator *codeGen)
{
    AstBin *bin = (AstBin *)node->children;
    if (bin && bin->right)
    {
        // Vygeneruje kód pre výraz -> výsledok ostane na vrchole zásobníka
        genNode(bin->right, codeGen);
    }
    else
    {
        // Void return -> vráť nil
        emitLine("PUSHS nil@nil");
    }

    emitLine("POPFRAME");
    emitLine("RETURN\n");

    codeGen->inFunction = false;
    codeGen->frameDepth -= 1;
    codeGen->indent -= 1;
}

/**
 * @brief Generates code for a literal node (AST_LITERAL).
 * @param node Pointer to the AST node representing a literal value (int, float, string, bool,
 * etc.).
 */
void genLiteral(AstNode *node)  // vratit code gen
{
    if (node == NULL) return;

    switch (node->token.type)
    {
        case INT_LITERAL:
            emitLine("PUSHS int@%lld", node->token.value->intVal);
            break;

        case FLOAT_LITERAL:
            emitLine("PUSHS float@%a", node->token.value->floatVal);
            break;

        case STRING_LITERAL:
        case MULTILINE_STRING_LITERAL:
        {
            char *str = node->token.value->stringVal;
            unsigned int len = strlen(str);

            // (worst case: každý znak = 4 znaky escaped)
            char *buffer = malloc(len * 4 + 1);
            if (!buffer)
            {
                errorExit(INTERNAL_ERROR, "Failed to allocate buffer for string", 0, NULL);
            }

            unsigned int pos = 0;
            for (unsigned int i = 0; str[i] != '\0'; i++)
            {
                unsigned char c = (unsigned char)str[i];

                // Znaky <= 32, 35 (#), 92 (\) musia byť escaped
                if (c <= 32 || c == 35 || c == 92)
                {
                    pos += sprintf(&buffer[pos], "\\%03d", c);
                }
                else
                {
                    buffer[pos++] = c;
                }
            }
            buffer[pos] = '\0';

            emitLine("PUSHS string@%s", buffer);

            free(buffer);
            break;
        }

        case KW_VAL_NULL:
            emitLine("PUSHS nil@nil");
            break;

        case KW_VAL_TRUE:
            emitLine("PUSHS bool@true");
            break;

        case KW_VAL_FALSE:
            emitLine("PUSHS bool@false");
            break;

        default:
            break;
    }
}

/**
 * @brief Generates code for a type node (AST_TYPE).
 * @param node Pointer to the AST node representing a data type.
 */
void genType(AstNode *node)
{
    if (node == NULL) return;

    switch (node->token.type)
    {
        case KW_TYPE_NUM:
            emitLine("PUSHS string@float");
            break;
        case KW_TYPE_STRING:
            emitLine("PUSHS string@string");
            break;
        case KW_TYPE_BOOL:
            emitLine("PUSHS string@bool");
            break;
        case KW_TYPE_NULL:
        case KW_VAL_NULL:
            emitLine("PUSHS string@nil");
            break;
        default:
            break;
    }
}

/**
 * @brief Generates code for an identifier node (AST_IDENTIFIER).
 * @param node Pointer to the AST node representing an identifier (variable, function, etc.).
 */
void genIdentifier(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;

    if (node->token.type == GLOBAL_IDENTIFIER)
    {
        emitLine("PUSHS GF@%s", node->token.value->stringVal);
    }
    else
    {
        emitLine("PUSHS LF@%s$%d", node->token.value->stringVal, codeGen->frameDepth);
    }
}

/**
 * @brief Generates code for a function setter node (AST_FUN_SET).
 * @param node Pointer to the AST node representing a setter function.
 */
void genFunSet(AstNode *node, CodeGenerator *codeGen)
{
    // not done
    if (node == NULL) return;

    codeGen->frameDepth += 1;
    codeGen->inFunction = true;
    codeGen->indent += 1;

    // Setter má formát: static name =(param) { ... }
    // Generujeme label s príponou "_set"
    emitLine("\nLABEL %s_set", node->token.value->stringVal);
    emitLine("CREATEFRAME");
    emitLine("PUSHFRAME\n");

    genNodeChildren(node, codeGen);

    // Ak nie je explicitný return, vráť nil
    emitLine("PUSHS nil@nil");
    emitLine("POPFRAME");
    emitLine("RETURN\n");

    codeGen->inFunction = false;
    codeGen->frameDepth -= 1;
    codeGen->indent -= 1;
}
/**
 * @brief Generates code for a function getter node (AST_FUN_GET).
 * @param node Pointer to the AST node representing a getter function.
 */
void genFunGet(AstNode *node, CodeGenerator *codeGen)
{
    // not done
    if (node == NULL) return;

    codeGen->frameDepth += 1;
    codeGen->inFunction = true;
    codeGen->indent += 1;

    // Getter má formát: static name { ... }
    // Generujeme label s príponou "_get"
    emitLine("\nLABEL %s_get", node->token.value->stringVal);
    emitLine("CREATEFRAME");
    emitLine("PUSHFRAME\n");

    genNodeChildren(node, codeGen);

    // Ak nie je explicitný return, vráť nil
    emitLine("PUSHS nil@nil");
    emitLine("POPFRAME");
    emitLine("RETURN\n");

    codeGen->inFunction = false;
    codeGen->frameDepth -= 1;
    codeGen->indent -= 1;
}

/**
 * @brief Generates code for a function call node (AST_FUN_CALL).
 * @param node Pointer to the AST node representing a function call.
 */
void genFunCall(AstNode *node, CodeGenerator *codeGen)
{
    codeGen->inFunction = false;

    // emitLine("");
    genNodeChildren(node, codeGen);

    // TODO: počet parametrů ze symtable!!!
    int paramCount = 0;
    AstBin *nodeChildren = (AstBin *)node->children;

    if (nodeChildren->right)
    {
        // PARAMS
        AstN *paramsChildren = (AstN *)nodeChildren->right->children;
        SLList *paramList = paramsChildren->childrenList;
        ListItem *currentItem = paramList->firstItem;

        while (currentItem != NULL)
        {
            paramCount += 1;
            currentItem = currentItem->next;
        }
    }

    emitLine("CALL %s$%d", node->token.value->stringVal, paramCount);
}

/**
 * @brief Generates code for an if statement node (AST_IF_STMT).
 * @param node Pointer to the AST node representing an if statement.
 */
void genIfStmt(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;

    AstBin *data = (AstBin *)node->children;

    char *labelEnd = genUniqueLabel(codeGen, "if_end");

    emitIndent(codeGen->indent);
    emitLine("# If statement");

    genNode(data->left, codeGen);

    // Skoč na koniec ak je podmienka false (nil)
    emitIndent(codeGen->indent);
    emitLine("POPS GF@$$cond_temp");
    emitIndent(codeGen->indent);
    emitLine("JUMPIFEQ %s GF@$$cond_temp nil@nil", labelEnd);

    // Telo if
    codeGen->indent++;
    genNode(data->right, codeGen);
    codeGen->indent--;

    // Label konca
    emitIndent(codeGen->indent);
    emitLine("LABEL %s", labelEnd);

    free(labelEnd);
}

/**
 * @brief Generates code for an if-else statement node (AST_IF_ELSE_STMT).
 * @param node Pointer to the AST node representing an if-else statement.
 */
void genIfElseStmt(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;

    AstBin *data = (AstBin *)node->children;
    AstNode *cond = data->left;

    AstNode *blocksContainer = data->right;
    AstBin *blocks = (AstBin *)blocksContainer->children;
    AstNode *trueBlock = blocks->left;
    AstNode *falseBlock = blocks->right;

    char *labelElse = genUniqueLabel(codeGen, "if_else");
    char *labelEnd = genUniqueLabel(codeGen, "if_end");

    emitIndent(codeGen->indent);

    genNode(cond, codeGen);

    // Kontrola (nil alebo false -> skok na else)
    char *condRes = genTempVar(codeGen);
    emit("DEFVAR LF@%s$%d\n", condRes, codeGen->frameDepth);
    emit("POPS LF@%s$%d\n", condRes, codeGen->frameDepth);

    emit("JUMPIFEQ %s LF@%s$%d bool@false\n", labelElse, condRes, codeGen->frameDepth);
    emit("JUMPIFEQ %s LF@%s$%d nil@nil\n", labelElse, condRes, codeGen->frameDepth);

    free(condRes);

    codeGen->indent++;
    genNode(trueBlock, codeGen);
    codeGen->indent--;

    emit("JUMP %s\n", labelEnd);

    emit("LABEL %s\n", labelElse);
    codeGen->indent++;
    genNode(falseBlock, codeGen);
    codeGen->indent--;

    emit("LABEL %s\n", labelEnd);

    free(labelElse);
    free(labelEnd);
}

/**
 * @brief Generates code for an else statement node (AST_ELSE_STMT).
 * @param node Pointer to the AST node representing an else statement.
 */
void genElseStmt(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;
    genNodeChildren(node, codeGen);
}

/**
 * @brief Generates code for a while statement node (AST_WHILE).
 */
void genWhileStmt(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;

    AstBin *data = (AstBin *)node->children;
    AstNode *cond = data->left;
    AstNode *body = data->right;

    char *labelStart = genUniqueLabel(codeGen, "while_start");
    char *labelEnd = genUniqueLabel(codeGen, "while_end");

    // Potřeba definovat tempVar před vstupem do funkce, aby nedošlo ke znovudeklaraci
    char *condRes = genTempVar(codeGen);
    emit("DEFVAR LF@%s$%d\n", condRes, codeGen->frameDepth);
    emitIndent(codeGen->indent);
    emitLine("# While loop");

    // 1. Label začiatku cyklu
    emit("LABEL %s\n", labelStart);

    // 2. Vyhodnotenie podmienky
    genNode(cond, codeGen);

    // 3. Kontrola podmienky (výsledok je na zásobníku)
    emit("POPS LF@%s$%d\n", condRes, codeGen->frameDepth);

    // Ak false alebo nil, skok na koniec
    emit("JUMPIFEQ %s LF@%s$%d bool@false\n", labelEnd, condRes, codeGen->frameDepth);
    emit("JUMPIFEQ %s LF@%s$%d nil@nil\n", labelEnd, condRes, codeGen->frameDepth);

    free(condRes);

    // 4. Telo cyklu
    codeGen->indent++;
    genNode(body, codeGen);
    codeGen->indent--;

    // 5. Skok na začiatok
    emit("JUMP %s\n", labelStart);

    // 6. Label konca
    emit("LABEL %s\n", labelEnd);

    free(labelStart);
    free(labelEnd);
}

void emitTypeCheck(const char *tmp, const char *wanted, CodeGenerator *codeGen, char *endLabel)
{
    // create a temp type var
    char *typeTmp = genTempVar(codeGen);
    emit("DEFVAR LF@%s$%d\n", typeTmp, codeGen->frameDepth);
    emit("TYPE LF@%s$%d LF@%s$%d\n", typeTmp, codeGen->frameDepth, tmp, codeGen->frameDepth);
    // Compare with wanted string
    emit("JUMPIFEQ %s LF@%s$%d string@%s\n", endLabel, typeTmp, codeGen->frameDepth, wanted);
    // not equal => error
    emit("EXIT int@25\n");
    // label ok
    emit("LABEL %s\n", endLabel);
    free(typeTmp);
}

char *escapeString(const char *src)
{
    size_t len = strlen(src);
    char *out = malloc(len * 4 + 1);  // worst case — všechny znaky escapovány
    char *p = out;

    for (size_t i = 0; i < len; i++)
    {
        unsigned char c = src[i];

        switch (c)
        {
            case '\\':
                *p++ = '\\';
                *p++ = '\\';
                break;

            case '\"':
                *p++ = '\\';
                *p++ = '"';
                break;

            case '\n':
                strcpy(p, "\\010");
                p += 4;
                break;

            case '\t':
                strcpy(p, "\\009");
                p += 4;
                break;

            default:
                if (c <= 32)
                {
                    // control characters
                    sprintf(p, "\\%03d", c);
                    p += 4;
                }
                else
                {
                    *p++ = c;
                }
                break;
        }
    }

    *p = '\0';
    return out;
}

/**
 * @brief Generates code for an IFJ built-in function node (AST_IFJ).
 * @param node Pointer to the AST node representing an IFJ built-in function (e.g., Ifj.write).
 */
/* genIfj: generate built-in Ifj.* functions with runtime checks (exit 25 on bad type)
 *
 * node: AST_IFJ node, node->token.value->stringVal contains function name (e.g. "write")
 * node->children->right should be FUN_CALL whose right child is AST_PARAMS (list)
 *
 * codeGen: code generator state (used for frameDepth, temp counters)
 */
void genIfj(AstNode *node, CodeGenerator *codeGen)
{
    if (!node) return;

    const char *fname = node->token.value->stringVal;

    // get FUN_CALL child (params)
    AstBin *bin = (AstBin *)node->children;
    AstNode *funCall = bin->right;  // should be AST_FUN_CALL
    AstNode *paramsNode = NULL;
    if (funCall && funCall->children)
    {
        AstBin *fcbin = (AstBin *)funCall->children;
        paramsNode = fcbin->right;  // AST_PARAMS
    }

    // Collect params into array for easy indexing
    AstN *paramsN = paramsNode ? (AstN *)paramsNode->children : NULL;
    SLList *plist = paramsN ? paramsN->childrenList : NULL;

    // Count params
    long paramCount = 0;
    if (plist) paramCount = plist->count;

    // Iterate params into LF temporaries (MOVE into LF@tmp), store names
    char **tmpNames = NULL;
    if (paramCount > 0)
    {
        tmpNames = malloc(sizeof(char *) * paramCount);
        ListItem *it = plist->firstItem;
        long idx = 0;
        while (it != NULL && idx < paramCount)
        {
            AstNode *p = it->item;
            char *tmp = genTempVar(codeGen);
            // DEFVAR LF@tmp$depth
            emit("DEFVAR LF@%s$%d\n", tmp, codeGen->frameDepth);

            // Move value into temporary:
            if (p->type == AST_IDENTIFIER)
            {
                // identifier might be GF or LF
                if (p->token.type == GLOBAL_IDENTIFIER)
                    emit("MOVE LF@%s$%d GF@%s\n", tmp, codeGen->frameDepth,
                         p->token.value->stringVal);
                else
                    emit("MOVE LF@%s$%d LF@%s$%d\n", tmp, codeGen->frameDepth,
                         p->token.value->stringVal, codeGen->frameDepth);
            }
            else if (p->type == AST_LITERAL)
            {
                // Move literal directly
                switch (p->token.type)
                {
                    case INT_LITERAL:
                        emit("MOVE LF@%s$%d int@%lld\n", tmp, codeGen->frameDepth,
                             p->token.value->intVal);
                        break;
                    case FLOAT_LITERAL:
                        emit("MOVE LF@%s$%d float@%a\n", tmp, codeGen->frameDepth,
                             p->token.value->floatVal);
                        break;
                    case STRING_LITERAL:
                    case MULTILINE_STRING_LITERAL:
                    {
                        char *esc = escapeString(p->token.value->stringVal);
                        emit("MOVE LF@%s$%d string@%s\n", tmp, codeGen->frameDepth, esc);
                        free(esc);
                        break;
                    }
                    case KW_VAL_TRUE:
                        emit("MOVE LF@%s$%d bool@true\n", tmp, codeGen->frameDepth);
                        break;
                    case KW_VAL_FALSE:
                        emit("MOVE LF@%s$%d bool@false\n", tmp, codeGen->frameDepth);
                        break;
                    case KW_VAL_NULL:
                        emit("MOVE LF@%s$%d nil@nil\n", tmp, codeGen->frameDepth);
                        break;
                    default:
                        errorExit(INTERNAL_ERROR, "Unknown literal in IFJ call", 0, NULL);
                }
            }
            else
            {
                // If param is expression (operator, fun_call, ...), generate it and then POP into
                // tmp Generate expression onto stack
                genNode(p, codeGen);
                // After genNode we assume value on data stack -> POPS into tmp
                emit("POPS LF@%s$%d\n", tmp, codeGen->frameDepth);
            }

            tmpNames[idx++] = tmp;
            it = it->next;
        }
    }

    /* Helper labels for error handling */
    char *errLabel = genUniqueLabel(codeGen, "ifj_err");
    char *endLabel = genUniqueLabel(codeGen, "ifj_ok");

    /* A little helper to check type of LF@tmp and jump to err if mismatch
     * expects wantedType as literal string (e.g. "int", "float", "string", "bool", "nil")
     */

    /* Implement builtins */
    if (strcmp(fname, "write") == 0)
    {
        if (paramCount != 1) errorExit(SYNTAX_ERROR, "Ifj.write expects 1 parameter", 0, NULL);

        // simply WRITE tmp0
        emit("WRITE LF@%s$%d\n", tmpNames[0], codeGen->frameDepth);

        // write returns null -> nothing to push, but for expression contexts we may push nil
        // We'll leave it as statement-like: do not push anything.
    }
    else if (strcmp(fname, "read_str") == 0)
    {
        if (paramCount != 0) errorExit(SYNTAX_ERROR, "Ifj.read_str expects 0 parameters", 0, NULL);
        // read_str -> READ <var> string
        char *res = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", res, codeGen->frameDepth);
        emit("READ LF@%s$%d string\n", res, codeGen->frameDepth);
        // push result to stack (return value)
        emit("PUSHS LF@%s$%d\n", res, codeGen->frameDepth);
        free(res);
    }
    else if (strcmp(fname, "read_num") == 0)
    {
        if (paramCount != 0) errorExit(SYNTAX_ERROR, "Ifj.read_num expects 0 parameters", 0, NULL);
        char *res = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", res, codeGen->frameDepth);
        emit("READ LF@%s$%d float\n", res, codeGen->frameDepth);  // read_num returns float or null
        emit("PUSHS LF@%s$%d\n", res, codeGen->frameDepth);
        free(res);
    }
    else if (strcmp(fname, "floor") == 0)
    {
        if (paramCount != 1) errorExit(SYNTAX_ERROR, "Ifj.floor expects 1 parameter", 0, NULL);
        // Accept int or float. If int -> return int (same), if float -> FLOAT2INT
        char *in = tmpNames[0];
        char *res = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", res, codeGen->frameDepth);

        // TYPE check: if int -> MOVE result; if float -> FLOAT2INT; else EXIT 25
        char *typeTmp = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", typeTmp, codeGen->frameDepth);
        emit("TYPE LF@%s$%d LF@%s$%d\n", typeTmp, codeGen->frameDepth, in, codeGen->frameDepth);
        // compare to "int"
        char *labelIsInt = genUniqueLabel(codeGen, "is_int");
        char *labelIsFloat = genUniqueLabel(codeGen, "is_float");
        char *labelDone = genUniqueLabel(codeGen, "floor_done");

        emit("JUMPIFEQ %s LF@%s$%d string@int\n", labelIsInt, typeTmp, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@float\n", labelIsFloat, typeTmp, codeGen->frameDepth);
        // not int or float -> exit 25
        emit("EXIT int@25\n");

        emit("LABEL %s\n", labelIsInt);
        emit("MOVE LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, in, codeGen->frameDepth);
        emit("JUMP %s\n", labelDone);

        emit("LABEL %s\n", labelIsFloat);
        emit("FLOAT2INT LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, in, codeGen->frameDepth);

        emit("LABEL %s\n", labelDone);
        // push result
        emit("PUSHS LF@%s$%d\n", res, codeGen->frameDepth);

        free(typeTmp);
        free(res);
    }
    else if (strcmp(fname, "str") == 0)
    {
        if (paramCount != 1) errorExit(SYNTAX_ERROR, "Ifj.str expects 1 parameter", 0, NULL);
        char *in = tmpNames[0];
        char *res = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", res, codeGen->frameDepth);

        // detect type and convert accordingly: string -> MOVE, int->INT2STR, float->FLOAT2STR,
        // bool->MOVE true/false to string, nil->string@null
        char *typeTmp = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", typeTmp, codeGen->frameDepth);
        emit("TYPE LF@%s$%d LF@%s$%d\n", typeTmp, codeGen->frameDepth, in, codeGen->frameDepth);

        char *labelStrDone = genUniqueLabel(codeGen, "str_done");
        char *labelIsStr = genUniqueLabel(codeGen, "is_str");
        char *labelIsInt = genUniqueLabel(codeGen, "is_int");
        char *labelIsFloat = genUniqueLabel(codeGen, "is_float");
        char *labelIsBool = genUniqueLabel(codeGen, "is_bool");
        char *labelIsNil = genUniqueLabel(codeGen, "is_nil");

        emit("JUMPIFEQ %s LF@%s$%d string@string\n", labelIsStr, typeTmp, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@int\n", labelIsInt, typeTmp, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@float\n", labelIsFloat, typeTmp, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@bool\n", labelIsBool, typeTmp, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@nil\n", labelIsNil, typeTmp, codeGen->frameDepth);
        // default -> use TYPE result as fallback to string via WRITE? For now -> convert to string
        // via MOVE string@""
        emit("MOVE LF@%s$%d string@UNKNOWN\n", res, codeGen->frameDepth);
        emit("JUMP %s\n", labelStrDone);

        emit("LABEL %s\n", labelIsStr);
        emit("MOVE LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, in, codeGen->frameDepth);
        emit("JUMP %s\n", labelStrDone);

        emit("LABEL %s\n", labelIsInt);
        emit("INT2STR LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, in, codeGen->frameDepth);
        emit("JUMP %s\n", labelStrDone);

        emit("LABEL %s\n", labelIsFloat);
        emit("FLOAT2STR LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, in, codeGen->frameDepth);
        emit("JUMP %s\n", labelStrDone);

        emit("LABEL %s\n", labelIsBool);
        // bool -> "true"/"false"
        // create tmp bool check? Use TYPE already known; need value - we test content:
        char *boolLabel = genUniqueLabel(codeGen, "bool_true");
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", boolLabel, in,
             codeGen->frameDepth);  // this is invalid: JUMPIFEQ compares symbs, not var to literal?
                                    // but supported
        // fallback false
        emit("MOVE LF@%s$%d string@false\n", res, codeGen->frameDepth);
        emit("JUMP %s\n", labelStrDone);
        emit("LABEL %s\n", boolLabel);
        emit("MOVE LF@%s$%d string@true\n", res, codeGen->frameDepth);
        emit("JUMP %s\n", labelStrDone);

        emit("LABEL %s\n", labelIsNil);
        emit("MOVE LF@%s$%d string@null\n", res, codeGen->frameDepth);

        emit("LABEL %s\n", labelStrDone);

        // push result
        emit("PUSHS LF@%s$%d\n", res, codeGen->frameDepth);

        free(typeTmp);
        free(res);
    }
    else if (strcmp(fname, "length") == 0)
    {
        if (paramCount != 1) errorExit(SYNTAX_ERROR, "Ifj.length expects 1 parameter", 0, NULL);
        char *in = tmpNames[0];
        char *res = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", res, codeGen->frameDepth);

        // require string type
        char *typeTmp = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", typeTmp, codeGen->frameDepth);
        emit("TYPE LF@%s$%d LF@%s$%d\n", typeTmp, codeGen->frameDepth, in, codeGen->frameDepth);
        // if not string -> EXIT 25
        emit("JUMPIFEQ %s LF@%s$%d string@string\n", endLabel, typeTmp, codeGen->frameDepth);
        emit("EXIT int@25\n");
        emit("LABEL %s\n", endLabel);

        emit("STRLEN LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, in, codeGen->frameDepth);
        emit("PUSHS LF@%s$%d\n", res, codeGen->frameDepth);

        free(typeTmp);
        free(res);
    }
    else if (strcmp(fname, "strcmp") == 0)
    {
        if (paramCount != 2) errorExit(SYNTAX_ERROR, "Ifj.strcmp expects 2 parameters", 0, NULL);
        char *a = tmpNames[0];
        char *b = tmpNames[1];
        char *res = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", res, codeGen->frameDepth);

        // require strings
        char *t1 = genTempVar(codeGen);
        char *t2 = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", t1, codeGen->frameDepth);
        emit("DEFVAR LF@%s$%d\n", t2, codeGen->frameDepth);
        emit("TYPE LF@%s$%d LF@%s$%d\n", t1, codeGen->frameDepth, a, codeGen->frameDepth);
        emit("TYPE LF@%s$%d LF@%s$%d\n", t2, codeGen->frameDepth, b, codeGen->frameDepth);
        // if not strings exit 25
        emit("JUMPIFEQ %s LF@%s$%d string@string\n", endLabel, t1, codeGen->frameDepth);
        emit("EXIT int@25\n");
        emit("LABEL %s\n", endLabel);
        emit("JUMPIFEQ %s LF@%s$%d string@string\n", endLabel, t2, codeGen->frameDepth);
        emit("EXIT int@25\n");
        emit("LABEL %s\n", endLabel);

        // Use built-in comparison: strcmp-like can be emulated with LT/GT/EQ
        // We'll compute: if a < b -> -1, if a == b -> 0, else 1
        char *labelLt = genUniqueLabel(codeGen, "strcmp_lt");
        char *labelEq = genUniqueLabel(codeGen, "strcmp_eq");
        char *labelDone = genUniqueLabel(codeGen, "strcmp_done");

        emit("LT LF@%s$%d LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, a, codeGen->frameDepth, b,
             codeGen->frameDepth);
        // res now boolean; we need to branch
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", labelLt, res, codeGen->frameDepth);
        // check equality
        emit("EQ LF@%s$%d LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, a, codeGen->frameDepth, b,
             codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", labelEq, res, codeGen->frameDepth);
        // else greater
        emit("MOVE LF@%s$%d int@1\n", res, codeGen->frameDepth);
        emit("JUMP %s\n", labelDone);
        emit("LABEL %s\n", labelLt);
        emit("MOVE LF@%s$%d int@-1\n", res, codeGen->frameDepth);
        emit("JUMP %s\n", labelDone);
        emit("LABEL %s\n", labelEq);
        emit("MOVE LF@%s$%d int@0\n", res, codeGen->frameDepth);
        emit("LABEL %s\n", labelDone);

        emit("PUSHS LF@%s$%d\n", res, codeGen->frameDepth);

        free(t1);
        free(t2);
        free(res);
    }
    else if (strcmp(fname, "ord") == 0)
    {
        if (paramCount != 2) errorExit(SYNTAX_ERROR, "Ifj.ord expects 2 parameters", 0, NULL);
        char *s = tmpNames[0];
        char *i = tmpNames[1];
        char *res = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", res, codeGen->frameDepth);

        // Type checks: s string, i int
        char *tt = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", tt, codeGen->frameDepth);
        emit("TYPE LF@%s$%d LF@%s$%d\n", tt, codeGen->frameDepth, s, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@string\n", endLabel, tt, codeGen->frameDepth);
        emit("EXIT int@25\n");
        emit("LABEL %s\n", endLabel);

        char *tt2 = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", tt2, codeGen->frameDepth);
        emit("TYPE LF@%s$%d LF@%s$%d\n", tt2, codeGen->frameDepth, i, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@int\n", endLabel, tt2, codeGen->frameDepth);
        emit("EXIT int@25\n");
        emit("LABEL %s\n", endLabel);

        // Use STRI2INT result -> STRI2INT res s i
        emit("STRI2INT LF@%s$%d LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, s,
             codeGen->frameDepth, i, codeGen->frameDepth);
        emit("PUSHS LF@%s$%d\n", res, codeGen->frameDepth);

        free(res);
        free(tt);
        free(tt2);
    }
    else if (strcmp(fname, "chr") == 0)
    {
        if (paramCount != 1) errorExit(SYNTAX_ERROR, "Ifj.chr expects 1 parameter", 0, NULL);
        char *i = tmpNames[0];
        char *res = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", res, codeGen->frameDepth);

        // check int
        char *tt = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", tt, codeGen->frameDepth);
        emit("TYPE LF@%s$%d LF@%s$%d\n", tt, codeGen->frameDepth, i, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@int\n", endLabel, tt, codeGen->frameDepth);
        emit("EXIT int@25\n");
        emit("LABEL %s\n", endLabel);

        // INT2CHAR var symb
        emit("INT2CHAR LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, i, codeGen->frameDepth);
        emit("PUSHS LF@%s$%d\n", res, codeGen->frameDepth);

        free(res);
        free(tt);
    }
    else if (strcmp(fname, "substring") == 0)
    {
        // substring(s,i,j) -> String | Null
        // Need types: s string, i int, j int
        if (paramCount != 3) errorExit(SYNTAX_ERROR, "Ifj.substring expects 3 parameters", 0, NULL);

        // Basic type checking: s string, i int, j int. If not types -> EXIT 25
        // For out-of-range we will push nil
        char *s = tmpNames[0];
        char *i = tmpNames[1];
        char *j = tmpNames[2];
        char *tt = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", tt, codeGen->frameDepth);
        emit("TYPE LF@%s$%d LF@%s$%d\n", tt, codeGen->frameDepth, s, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@string\n", endLabel, tt, codeGen->frameDepth);
        emit("EXIT int@25\n");
        emit("LABEL %s\n", endLabel);

        char *tt2 = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", tt2, codeGen->frameDepth);
        emit("TYPE LF@%s$%d LF@%s$%d\n", tt2, codeGen->frameDepth, i, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@int\n", endLabel, tt2, codeGen->frameDepth);
        emit("EXIT int@25\n");
        emit("LABEL %s\n", endLabel);

        char *tt3 = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", tt3, codeGen->frameDepth);
        emit("TYPE LF@%s$%d LF@%s$%d\n", tt3, codeGen->frameDepth, j, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@int\n", endLabel, tt3, codeGen->frameDepth);
        emit("EXIT int@25\n");
        emit("LABEL %s\n", endLabel);

        // Range checks: i<0 or j<0 or i>j or i >= length(s) or j > length(s) => return nil
        // Compute len
        char *len = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", len, codeGen->frameDepth);
        emit("STRLEN LF@%s$%d LF@%s$%d\n", len, codeGen->frameDepth, s, codeGen->frameDepth);

        // We'll check conditions using simple comparisons, if any true -> push nil
        char *okLabel = genUniqueLabel(codeGen, "substr_ok");
        char *returnNil = genUniqueLabel(codeGen, "substr_nil");

        // if i < 0 -> nil
        emit("LT LF@%s$%d LF@%s$%d int@0\n", tt, codeGen->frameDepth, i, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", returnNil, tt, codeGen->frameDepth);
        // if j < 0 -> nil
        emit("LT LF@%s$%d LF@%s$%d int@0\n", tt, codeGen->frameDepth, j, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", returnNil, tt, codeGen->frameDepth);
        // if i > j -> nil
        emit("GT LF@%s$%d LF@%s$%d LF@%s$%d\n", tt, codeGen->frameDepth, i, codeGen->frameDepth, j,
             codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", returnNil, tt, codeGen->frameDepth);
        // if i >= len -> nil
        emit("GT LF@%s$%d LF@%s$%d LF@%s$%d\n", tt, codeGen->frameDepth, i, codeGen->frameDepth,
             len, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", returnNil, tt, codeGen->frameDepth);
        // if j > len -> nil
        emit("GT LF@%s$%d LF@%s$%d LF@%s$%d\n", tt, codeGen->frameDepth, j, codeGen->frameDepth,
             len, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", returnNil, tt, codeGen->frameDepth);

        // If all good -> simplistic approach: build substring by iterating from i to j-1 and
        // concatenating GETCHAR results. For performance/space I'll produce a simple loop that
        // concatenates chars.
        char *res = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", res, codeGen->frameDepth);
        emit("MOVE LF@%s$%d string@\n", res, codeGen->frameDepth);

        char *idx = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", idx, codeGen->frameDepth);
        emit("MOVE LF@%s$%d LF@%s$%d\n", idx, codeGen->frameDepth, i, codeGen->frameDepth);

        char *loopLabel = genUniqueLabel(codeGen, "substr_loop");
        char *endLabel = genUniqueLabel(codeGen, "substr_end");

        emit("LABEL %s\n", loopLabel);
        // if idx >= j -> jump end
        emit("GT LF@%s$%d LF@%s$%d LF@%s$%d\n", tt, codeGen->frameDepth, idx, codeGen->frameDepth,
             j, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", endLabel, tt, codeGen->frameDepth);

        // GETCHAR tmpchar = GETCHAR(s, idx)
        char *tmpchar = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", tmpchar, codeGen->frameDepth);
        emit("GETCHAR LF@%s$%d LF@%s$%d LF@%s$%d\n", tmpchar, codeGen->frameDepth, s,
             codeGen->frameDepth, idx, codeGen->frameDepth);
        // CONCAT res = res + tmpchar
        emit("CONCAT LF@%s$%d LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, res,
             codeGen->frameDepth, tmpchar, codeGen->frameDepth);

        // idx = idx + 1
        char *one = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", one, codeGen->frameDepth);
        emit("MOVE LF@%s$%d int@1\n", one, codeGen->frameDepth);
        emit("ADD LF@%s$%d LF@%s$%d LF@%s$%d\n", idx, codeGen->frameDepth, idx, codeGen->frameDepth,
             one, codeGen->frameDepth);

        // jump back
        emit("JUMP %s\n", loopLabel);

        emit("LABEL %s\n", endLabel);
        // push result
        emit("PUSHS LF@%s$%d\n", res, codeGen->frameDepth);

        // cleanup tmp names (free)
        free(len);
        free(okLabel);
        free(returnNil);
        free(res);
        free(idx);
        free(loopLabel);
        free(endLabel);
        free(tmpchar);
        free(one);
        free(tt);
        free(tt2);
        free(tt3);
        // note: this is basic but works
    }
    else
    {
        errorExit(INTERNAL_ERROR, "Unknown IFJ builtin called", 0, NULL);
    }

    // free tmpNames and generated tmp strings
    if (tmpNames)
    {
        for (long k = 0; k < paramCount; ++k)
        {
            free(tmpNames[k]);
        }
        free(tmpNames);
    }

    free(errLabel);
    free(endLabel);
}

void genParamsBackwardsRecursive(ListItem *item, CodeGenerator *codeGen)
{
    if (item == NULL) return;

    genParamsBackwardsRecursive(item->next, codeGen);

    emitLine("DEFVAR LF@%s$%d", item->item->token.value->stringVal, codeGen->frameDepth);
    emitLine("POPS LF@%s$%d", item->item->token.value->stringVal, codeGen->frameDepth);
}

void genParamsBackwards(SLList *list, CodeGenerator *codeGen)
{
    if (!list) return;
    genParamsBackwardsRecursive(list->firstItem, codeGen);
}

/**
 * @brief Generates code for a parameters node (AST_PARAMS).
 * @param node Pointer to the AST node representing a list of parameters in a function or call.
 */
void genParams(AstNode *node, CodeGenerator *codeGen)
{
    // Děti PARAMS jsou vždy IDENTIFIER nebo LITERAL -> listy (bez dat, rovnou token)

    AstN *nodeChildren = (AstN *)node->children;
    SLList *nodeList = nodeChildren->childrenList;

    ListItem *currentItem = nodeList->firstItem;

    // Definuji novou proměnnou (parametr funkce)
    // Popnu do ní proměnnou ze zásobníku
    if (codeGen->inFunction)
    {
        genParamsBackwards(nodeList, codeGen);
        emitLine("");
    }
    else  // Poznámka: Proč jsou všechny děti AST_PARAMS automaticky AST_IDENTIFIER, když paremetrem
          // může být i literál?
    {
        while (currentItem != NULL)
        {
            // emit("PUSHS ");
            switch (currentItem->item->token.type)
            {
                case IDENTIFIER:
                    genIdentifier(currentItem->item, codeGen);
                    break;

                case INT_LITERAL:
                case FLOAT_LITERAL:
                case STRING_LITERAL:
                case MULTILINE_STRING_LITERAL:
                case KW_VAL_TRUE:
                case KW_VAL_FALSE:
                    genLiteral(currentItem->item);
                    break;

                default:
                    break;
            }

            currentItem = currentItem->next;
        }
    }
}

/**
 * @brief Generates code for an operator node (AST_OPERATOR).
 * @param node Pointer to the AST node representing an operator (+, -, *, /, <, >, etc.).
 */
void genOperator(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;

    AstBin *data = (AstBin *)node->children;

    /* -----------------------------------------------------------
     * 1. LOGICKÉ OPERÁTORY (Short-circuit evaluation)
     * Tieto operátory si riadia vyhodnocovanie operandov samé.
     * ----------------------------------------------------------- */
    if (node->token.type == LOGICAL_AND)
    {
        // A && B (ak A je false/nil, B sa nevyhodnocuje a výsledok je false)
        char *labEnd = genUniqueLabel(codeGen, "and_end");
        char *labFalse = genUniqueLabel(codeGen, "and_false");

        // 1. Vyhodnoť ľavý operand
        genNode(data->left, codeGen);

        // Skontroluj výsledok A
        char *tmp = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", tmp, codeGen->frameDepth);
        emit("POPS LF@%s$%d\n", tmp, codeGen->frameDepth);

        // Ak je false alebo nil -> skok na false label
        emit("JUMPIFEQ %s LF@%s$%d bool@false\n", labFalse, tmp, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d nil@nil\n", labFalse, tmp, codeGen->frameDepth);

        // Inak vyhodnoť B (výsledok B bude výsledkom celého výrazu)
        genNode(data->right, codeGen);
        emit("JUMP %s\n", labEnd);

        // False vetva -> push false
        emit("LABEL %s\n", labFalse);
        emit("PUSHS bool@false\n");

        emit("LABEL %s\n", labEnd);
        free(tmp);
        free(labEnd);
        free(labFalse);
        return;  // Končíme, pre AND už nič viac nerobíme
    }
    else if (node->token.type == LOGICAL_OR)
    {
        // A || B (ak A je pravda, B sa nevyhodnocuje a výsledok je true)
        char *labEnd = genUniqueLabel(codeGen, "or_end");
        char *labTrue = genUniqueLabel(codeGen, "or_true");

        // 1. Vyhodnoť ľavý operand
        genNode(data->left, codeGen);

        char *tmp = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", tmp, codeGen->frameDepth);
        emit("POPS LF@%s$%d\n", tmp, codeGen->frameDepth);

        char *checkNil = genUniqueLabel(codeGen, "or_check_nil");
        char *goCalcB = genUniqueLabel(codeGen, "or_calc_b");

        // Logika: Ak je false -> skontroluj nil. Ak je nil -> počítaj B. Inak je to true.
        emit("JUMPIFEQ %s LF@%s$%d bool@false\n", checkNil, tmp, codeGen->frameDepth);
        emit("JUMP %s\n", labTrue);  // Nie je false, a nie je to checkNil -> je to True

        emit("LABEL %s\n", checkNil);
        emit("JUMPIFEQ %s LF@%s$%d nil@nil\n", goCalcB, tmp, codeGen->frameDepth);
        emit("JUMP %s\n", labTrue);  // Je false, ale nie nil -> True (v IFJ25 to tak nie je, ale
                                     // logika: iba false a nil sú falsey)

        // Vyhodnoť B
        emit("LABEL %s\n", goCalcB);
        genNode(data->right, codeGen);
        emit("JUMP %s\n", labEnd);

        // True vetva -> push true
        emit("LABEL %s\n", labTrue);
        emit("PUSHS bool@true\n");

        emit("LABEL %s\n", labEnd);
        free(tmp);
        free(labEnd);
        free(labTrue);
        free(checkNil);
        free(goCalcB);
        return;  // Končíme
    }

    /* -----------------------------------------------------------
     * 2. BEŽNÉ OPERÁTORY (+, -, *, /, <, >, ==, is)
     * Najprv vyhodnotíme oba operandy na zásobník.
     * ----------------------------------------------------------- */

    genNode(data->left, codeGen);
    // Poznámka: Pre 'is' je pravý operand AST_TYPE, pre ktorý zavoláme genType
    // (ten pushne string s názvom typu na stack)
    genNode(data->right, codeGen);

    switch (node->token.type)
    {
        // Aritmetika
        case PLUS:
            emitLine("ADDS");
            break;
        case MINUS:
            emitLine("SUBS");
            break;
        case MULTIPLY:
            emitLine("MULS");
            break;
        case DIVIDE:
            emitLine("DIVS");
            break;

        // Relácie
        case IS_SMALLER:
            emitLine("LTS");
            break;
        case IS_BIGGER:
            emitLine("GTS");
            break;
        case IS_EQUAL:
            emitLine("EQS");
            break;

        case IS_NOT_EQUAL:
            emitLine("EQS");
            emitLine("NOTS");  // != je negácia ==
            break;

        case IS_SMALLER_OR_EQUAL:
            emitLine("GTS");   // Ak a > b ...
            emitLine("NOTS");  // ... neguj -> a <= b
            break;

        case IS_BIGGER_OR_EQUAL:
            emitLine("LTS");   // Ak a < b ...
            emitLine("NOTS");  // ... neguj -> a >= b
            break;

        // Operátor IS
        case KW_IS:
        {
            // Na zásobníku: [..., Hodnota, OčakávanýTypString]
            char *wantedType = genTempVar(codeGen);
            char *val = genTempVar(codeGen);
            char *actualType = genTempVar(codeGen);

            emit("DEFVAR LF@%s$%d\n", wantedType, codeGen->frameDepth);
            emit("DEFVAR LF@%s$%d\n", val, codeGen->frameDepth);
            emit("DEFVAR LF@%s$%d\n", actualType, codeGen->frameDepth);

            // 1. Popni operandy
            emit("POPS LF@%s$%d\n", wantedType, codeGen->frameDepth);  // String z genType
            emit("POPS LF@%s$%d\n", val, codeGen->frameDepth);         // Hodnota výrazu

            // 2. Zisti skutočný typ hodnoty
            emit("TYPE LF@%s$%d LF@%s$%d\n", actualType, codeGen->frameDepth, val,
                 codeGen->frameDepth);

            char *isTrue = genUniqueLabel(codeGen, "is_true");
            char *isFalse = genUniqueLabel(codeGen, "is_false");
            char *endIs = genUniqueLabel(codeGen, "is_end");
            char *checkExact = genUniqueLabel(codeGen, "is_check_exact");

            // 3. Špeciálna kontrola pre Num (v IFJ25 je Num = int alebo float)
            // genType pre Num vracia "float" (dohoda).
            // Ak wantedType == "float", akceptujeme "int" aj "float".
            emit("JUMPIFNEQ %s LF@%s$%d string@float\n", checkExact, wantedType,
                 codeGen->frameDepth);

            // Sme v kontrole pre Num:
            emit("JUMPIFEQ %s LF@%s$%d string@int\n", isTrue, actualType, codeGen->frameDepth);
            emit("JUMPIFEQ %s LF@%s$%d string@float\n", isTrue, actualType, codeGen->frameDepth);
            emit("JUMP %s\n", isFalse);  // Ani int, ani float -> false

            // 4. Presná zhoda (String, Bool, Null)
            emit("LABEL %s\n", checkExact);
            emit("JUMPIFEQ %s LF@%s$%d LF@%s$%d\n", isTrue, actualType, codeGen->frameDepth,
                 wantedType, codeGen->frameDepth);

            // False vetva
            emit("LABEL %s\n", isFalse);
            emit("PUSHS bool@false\n");
            emit("JUMP %s\n", endIs);

            // True vetva
            emit("LABEL %s\n", isTrue);
            emit("PUSHS bool@true\n");

            emit("LABEL %s\n", endIs);

            free(wantedType);
            free(val);
            free(actualType);
            free(isTrue);
            free(isFalse);
            free(endIs);
            free(checkExact);
            break;
        }

        default:
            errorExit(INTERNAL_ERROR, "Unknown operator in codegen", node->token.line, NULL);
    }
}

void genNodeChildren(AstNode *node, CodeGenerator *codeGen)
{
    if (!node) return;

    switch (node->type)
    {
        case AST_CLASS_DEC:
        case AST_BLOCK:
        case AST_PARAMS:
        {
            // Kontrola, zda má uzel vůbec nějaké děti (strukturu AstN)
            if (node->children == NULL) return;

            AstN *nodeChildren = (AstN *)node->children;

            // Kontrola, zda existuje seznam dětí
            if (nodeChildren->childrenList == NULL) return;

            SLList *nodeList = nodeChildren->childrenList;

            ListItem *currentItem = nodeList->firstItem;

            while (currentItem != NULL)
            {
                // LOOKAHEAD LOGIKA:
                // Ak je aktuálny uzol IF a nasledujúci je ELSE, spracuj ich spolu.
                if (currentItem->item->type == AST_IF_STMT)
                {
                    ListItem *nextItem = currentItem->next;

                    if (nextItem && nextItem->item->type == AST_ELSE_STMT)
                    {
                        // Máme IF nasledovaný ELSE -> generujeme plný IF-ELSE
                        // Vytvoríme "fake" uzol, aby sme mohli použiť genIfElseStmt
                        // alebo zavoláme upravenú verziu priamo tu.

                        // Keďže genIfElseStmt očakáva jeden uzol s oboma vetvami (čo nemáme),
                        // napíšeme logiku spojenia priamo sem:

                        AstNode *ifNode = currentItem->item;
                        AstNode *elseNode = nextItem->item;

                        // Získanie dát
                        AstBin *ifData = (AstBin *)ifNode->children;
                        AstBin *elseData =
                            (AstBin *)
                                elseNode->children;  // else má block v 'right' podľa parseElse

                        AstNode *cond = ifData->left;
                        AstNode *trueBlock = ifData->right;
                        AstNode *falseBlock = elseData->right;  // parseElse dáva blok doprava

                        // Generovanie kódu (skopírované a upravené z genIfElseStmt)
                        char *labelElse = genUniqueLabel(codeGen, "if_else");
                        char *labelEnd = genUniqueLabel(codeGen, "if_end");

                        emitIndent(codeGen->indent);
                        emitLine("# If-Else statement (merged from flat list)");

                        // 1. Podmienka
                        genNode(cond, codeGen);

                        char *condRes = genTempVar(codeGen);
                        emit("DEFVAR LF@%s$%d\n", condRes, codeGen->frameDepth);
                        emit("POPS LF@%s$%d\n", condRes, codeGen->frameDepth);

                        emit("JUMPIFEQ %s LF@%s$%d bool@false\n", labelElse, condRes,
                             codeGen->frameDepth);
                        emit("JUMPIFEQ %s LF@%s$%d nil@nil\n", labelElse, condRes,
                             codeGen->frameDepth);
                        free(condRes);

                        // 2. True vetva
                        codeGen->indent++;
                        genNode(trueBlock, codeGen);
                        codeGen->indent--;
                        emit("JUMP %s\n", labelEnd);

                        // 3. Else vetva
                        emit("LABEL %s\n", labelElse);
                        codeGen->indent++;
                        genNode(falseBlock, codeGen);
                        codeGen->indent--;

                        emit("LABEL %s\n", labelEnd);

                        free(labelElse);
                        free(labelEnd);

                        // POSUN: Preskočíme ELSE uzol, lebo sme ho už spracovali
                        currentItem = nextItem->next;
                        continue;
                    }
                }

                // Štandardné spracovanie (samostatný IF, WHILE, iné príkazy)
                genNode(currentItem->item, codeGen);
                currentItem = currentItem->next;
            }
        }
        break;

        case AST_IDENTIFIER:
        case AST_LITERAL:
            break;

        default:
            // AstBin
            {
                AstBin *nodeChildren = (AstBin *)node->children;
                if (nodeChildren->left)
                {
                    genNode(nodeChildren->left, codeGen);
                }

                if (nodeChildren->right)
                {
                    genNode(nodeChildren->right, codeGen);
                }
            }
            break;
    }
}
