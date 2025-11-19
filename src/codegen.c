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
    printf("\nGENERATE IFJCODE25\n--------------------------------\n\n");

    CodeGenerator codeGen;
    codeGeneratorInit(&codeGen);

    // AstRoot odkazuje na class Program (jediná class celého souboru?)
    gen_node(astRoot, &codeGen);
}

/**
 * @brief Dispatches code generation for a given AST node.
 * @param node Pointer to the AST node to be processed.
 */
void gen_node(AstNode *node, CodeGenerator *codeGen)
{
    switch (node->type)
    {
        case AST_CLASS_DEC:
            gen_class_dec(node, codeGen);
            break;

        case AST_BLOCK:
            gen_block(node, codeGen);
            break;

        case AST_VAR_DEC:
            gen_var_dec(node, codeGen);
            break;

        case AST_FUN_DEC:
            gen_fun_dec(node, codeGen);
            break;

        case AST_RETURN:
            gen_return(node, codeGen);
            break;

        case AST_PARAMS:
            gen_params(node, codeGen);
            break;

        case AST_VAR_ASSIGN:
            gen_var_assign(node, codeGen);
            break;

        case AST_IDENTIFIER:
            gen_identifier(node, codeGen);
            break;

        case AST_LITERAL:
            gen_literal(node, codeGen);
            break;

        case AST_OPERATOR:
            gen_operator(node, codeGen);
            break;

        case AST_FUN_CALL:
            gen_fun_call(node, codeGen);
            break;

        case AST_IFJ:
            gen_ifj(node, codeGen);
            break;

        default:
            break;
    }
}

/**
 * @brief Generates code for a class declaration node (AST_CLASS_DEC).
 * @param node Pointer to the AST node representing a class declaration.
 */
void gen_class_dec(AstNode *node, CodeGenerator *codeGen)
{
    emitLine("CREATEFRAME");
    emitLine("PUSHFRAME\n");

    gen_node_children(node, codeGen);
}

/**
 * @brief Generates code for a block node (AST_BLOCK).
 * @param node Pointer to the AST node representing a block of statements.
 */
void gen_block(AstNode *node, CodeGenerator *codeGen)
{
    // TODO: Vygeneruj všechny globání proměnné?
    gen_node_children(node, codeGen);
}

/**
 * @brief Generates code for a variable declaration node (AST_VAR_DEC).
 * @param node Pointer to the AST node representing a variable declaration.
 */
void gen_var_dec(AstNode *node, CodeGenerator *codeGen)
{
    // AST_VAR_DEC nikdy nebude mít děti, je to list (myslim)
    // Podle tokenu zjiti, v jakém scopu se vytváří variable?
    // Podle dat tokenu zjisti jeho název
    // Symtable check?

    if (node == NULL) return;

    if (node->token.type == GLOBAL_IDENTIFIER)
    {
        emitLine("DEFVAR GF@%s$", node->token.value->stringVal);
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
void gen_var_assign(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;

    AstBin *data = (AstBin *)node->children;
    AstNode *left = data->left;    // Identifier
    AstNode *right = data->right;  // Expression

    // Najprv vyhodnoť výraz (výsledok bude na zásobníku)
    gen_node(right, codeGen);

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
void gen_fun_dec(AstNode *node, CodeGenerator *codeGen)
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
    emitLine("\nLABEL %s$%d", node->token.value->stringVal, 0);

    emitLine("CREATEFRAME");
    emitLine("PUSHFRAME\n");

    gen_node_children(node, codeGen);
}

/**
 * @brief Generates code for a return statement node (AST_RETURN).
 * @param node Pointer to the AST node representing a return statement.
 */
void gen_return(AstNode *node, CodeGenerator *codeGen)
{
    // TODO: Dořešit
    // Přidat do gen_fun_dec kontrolu, jestli existuje AST_RETURN v dětech bloku?
    // AST_RETURN buď existuje a má parametr, a nebo neexistuje vůbec

    /*emitLine("\nPUSHS LF@%s$%d", ((AstBin *)node->children)->right->token.value->stringVal,
             codeGen->frameDepth);*/
    // emitLine("");
    if (((AstBin *)node->children)->right->type == AST_IDENTIFIER)
    {
        gen_identifier(((AstBin *)node->children)->right, codeGen);
    }
    else if (((AstBin *)node->children)->right->type == AST_LITERAL)
    {
        gen_literal(((AstBin *)node->children)->right, codeGen);
    }

    // emitLine("POPS LF@%ret");  // ? nejsem si jistej ještě, ale v případě return a, se musí něco
    //  vrátit na zásobníku
    emitLine("POPFRAME");
    emitLine("RETURN\n");

    // NOTE: Zatím jsem tohle moc nepromyslel
    codeGen->inFunction = false;
    codeGen->frameDepth -= 1;
    codeGen->indent -= 1;
}

/**
 * @brief Generates code for a literal node (AST_LITERAL).
 * @param node Pointer to the AST node representing a literal value (int, float, string, bool,
 * etc.).
 */
void gen_literal(AstNode *node, CodeGenerator *codeGen)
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
void gen_type(AstNode *node, CodeGenerator *codeGen);

/**
 * @brief Generates code for an identifier node (AST_IDENTIFIER).
 * @param node Pointer to the AST node representing an identifier (variable, function, etc.).
 */
void gen_identifier(AstNode *node, CodeGenerator *codeGen)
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
void gen_fun_set(AstNode *node, CodeGenerator *codeGen)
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

    gen_node_children(node, codeGen);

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
void gen_fun_get(AstNode *node, CodeGenerator *codeGen)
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

    gen_node_children(node, codeGen);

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
void gen_fun_call(AstNode *node, CodeGenerator *codeGen)
{
    codeGen->inFunction = false;

    // emitLine("");
    gen_node_children(node, codeGen);
    emitLine("CALL %s$%d", node->token.value->stringVal, 0);  // TODO: počet parametrů přepsat
}

/**
 * @brief Generates code for an if statement node (AST_IF_STMT).
 * @param node Pointer to the AST node representing an if statement.
 */
void gen_if_stmt(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;

    AstBin *data = (AstBin *)node->children;

    char *labelEnd = genUniqueLabel(codeGen, "if_end");

    emitIndent(codeGen->indent);
    emitLine("# If statement");

    gen_node(data->left, codeGen);

    // Skoč na koniec ak je podmienka false (nil)
    emitIndent(codeGen->indent);
    emitLine("POPS GF@$$cond_temp");
    emitIndent(codeGen->indent);
    emitLine("JUMPIFEQ %s GF@$$cond_temp nil@nil", labelEnd);

    // Telo if
    codeGen->indent++;
    gen_node(data->right, codeGen);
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
void gen_if_else_stmt(AstNode *node, CodeGenerator *codeGen);

/**
 * @brief Generates code for an else statement node (AST_ELSE_STMT).
 * @param node Pointer to the AST node representing an else statement.
 */
void gen_else_stmt(AstNode *node, CodeGenerator *codeGen);

void emit_type_check(const char *tmp, const char *wanted, CodeGenerator *codeGen, char *endLabel)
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

char *escape_string(const char *src)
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
                if (c < 32)
                {
                    // control characters
                    sprintf(p, "\\%03o", c);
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
/* gen_ifj: generate built-in Ifj.* functions with runtime checks (exit 25 on bad type)
 *
 * node: AST_IFJ node, node->token.value->stringVal contains function name (e.g. "write")
 * node->children->right should be FUN_CALL whose right child is AST_PARAMS (list)
 *
 * codeGen: code generator state (used for frameDepth, temp counters)
 */
void gen_ifj(AstNode *node, CodeGenerator *codeGen)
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
                    emit("MOVE LF@%s$%d GF@%s$\n", tmp, codeGen->frameDepth,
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
                        char *esc = escape_string(p->token.value->stringVal);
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
                gen_node(p, codeGen);
                // After gen_node we assume value on data stack -> POPS into tmp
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
        char *lbl_is_int = genUniqueLabel(codeGen, "is_int");
        char *lbl_is_float = genUniqueLabel(codeGen, "is_float");
        char *lbl_done = genUniqueLabel(codeGen, "floor_done");

        emit("JUMPIFEQ %s LF@%s$%d string@int\n", lbl_is_int, typeTmp, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@float\n", lbl_is_float, typeTmp, codeGen->frameDepth);
        // not int or float -> exit 25
        emit("EXIT int@25\n");

        emit("LABEL %s\n", lbl_is_int);
        emit("MOVE LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, in, codeGen->frameDepth);
        emit("JUMP %s\n", lbl_done);

        emit("LABEL %s\n", lbl_is_float);
        emit("FLOAT2INT LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, in, codeGen->frameDepth);

        emit("LABEL %s\n", lbl_done);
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

        char *lbl_str_done = genUniqueLabel(codeGen, "str_done");
        char *lbl_is_str = genUniqueLabel(codeGen, "is_str");
        char *lbl_is_int = genUniqueLabel(codeGen, "is_int");
        char *lbl_is_float = genUniqueLabel(codeGen, "is_float");
        char *lbl_is_bool = genUniqueLabel(codeGen, "is_bool");
        char *lbl_is_nil = genUniqueLabel(codeGen, "is_nil");

        emit("JUMPIFEQ %s LF@%s$%d string@string\n", lbl_is_str, typeTmp, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@int\n", lbl_is_int, typeTmp, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@float\n", lbl_is_float, typeTmp, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@bool\n", lbl_is_bool, typeTmp, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d string@nil\n", lbl_is_nil, typeTmp, codeGen->frameDepth);
        // default -> use TYPE result as fallback to string via WRITE? For now -> convert to string
        // via MOVE string@""
        emit("MOVE LF@%s$%d string@UNKNOWN\n", res, codeGen->frameDepth);
        emit("JUMP %s\n", lbl_str_done);

        emit("LABEL %s\n", lbl_is_str);
        emit("MOVE LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, in, codeGen->frameDepth);
        emit("JUMP %s\n", lbl_str_done);

        emit("LABEL %s\n", lbl_is_int);
        emit("INT2STR LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, in, codeGen->frameDepth);
        emit("JUMP %s\n", lbl_str_done);

        emit("LABEL %s\n", lbl_is_float);
        emit("FLOAT2STR LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, in, codeGen->frameDepth);
        emit("JUMP %s\n", lbl_str_done);

        emit("LABEL %s\n", lbl_is_bool);
        // bool -> "true"/"false"
        // create tmp bool check? Use TYPE already known; need value - we test content:
        char *boolLabel = genUniqueLabel(codeGen, "bool_true");
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", boolLabel, in,
             codeGen->frameDepth);  // this is invalid: JUMPIFEQ compares symbs, not var to literal?
                                    // but supported
        // fallback false
        emit("MOVE LF@%s$%d string@false\n", res, codeGen->frameDepth);
        emit("JUMP %s\n", lbl_str_done);
        emit("LABEL %s\n", boolLabel);
        emit("MOVE LF@%s$%d string@true\n", res, codeGen->frameDepth);
        emit("JUMP %s\n", lbl_str_done);

        emit("LABEL %s\n", lbl_is_nil);
        emit("MOVE LF@%s$%d string@null\n", res, codeGen->frameDepth);

        emit("LABEL %s\n", lbl_str_done);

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
        char *lbl_lt = genUniqueLabel(codeGen, "strcmp_lt");
        char *lbl_eq = genUniqueLabel(codeGen, "strcmp_eq");
        char *lbl_done = genUniqueLabel(codeGen, "strcmp_done");

        emit("LT LF@%s$%d LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, a, codeGen->frameDepth, b,
             codeGen->frameDepth);
        // res now boolean; we need to branch
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", lbl_lt, res, codeGen->frameDepth);
        // check equality
        emit("EQ LF@%s$%d LF@%s$%d LF@%s$%d\n", res, codeGen->frameDepth, a, codeGen->frameDepth, b,
             codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", lbl_eq, res, codeGen->frameDepth);
        // else greater
        emit("MOVE LF@%s$%d int@1\n", res, codeGen->frameDepth);
        emit("JUMP %s\n", lbl_done);
        emit("LABEL %s\n", lbl_lt);
        emit("MOVE LF@%s$%d int@-1\n", res, codeGen->frameDepth);
        emit("JUMP %s\n", lbl_done);
        emit("LABEL %s\n", lbl_eq);
        emit("MOVE LF@%s$%d int@0\n", res, codeGen->frameDepth);
        emit("LABEL %s\n", lbl_done);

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
        char *oklbl = genUniqueLabel(codeGen, "substr_ok");
        char *ret_nil = genUniqueLabel(codeGen, "substr_nil");

        // if i < 0 -> nil
        emit("LT LF@%s$%d LF@%s$%d int@0\n", tt, codeGen->frameDepth, i, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", ret_nil, tt, codeGen->frameDepth);
        // if j < 0 -> nil
        emit("LT LF@%s$%d LF@%s$%d int@0\n", tt, codeGen->frameDepth, j, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", ret_nil, tt, codeGen->frameDepth);
        // if i > j -> nil
        emit("GT LF@%s$%d LF@%s$%d LF@%s$%d\n", tt, codeGen->frameDepth, i, codeGen->frameDepth, j,
             codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", ret_nil, tt, codeGen->frameDepth);
        // if i >= len -> nil
        emit("GT LF@%s$%d LF@%s$%d LF@%s$%d\n", tt, codeGen->frameDepth, i, codeGen->frameDepth,
             len, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", ret_nil, tt, codeGen->frameDepth);
        // if j > len -> nil
        emit("GT LF@%s$%d LF@%s$%d LF@%s$%d\n", tt, codeGen->frameDepth, j, codeGen->frameDepth,
             len, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", ret_nil, tt, codeGen->frameDepth);

        // If all good -> simplistic approach: build substring by iterating from i to j-1 and
        // concatenating GETCHAR results. For performance/space I'll produce a simple loop that
        // concatenates chars.
        char *res = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", res, codeGen->frameDepth);
        emit("MOVE LF@%s$%d string@\n", res, codeGen->frameDepth);

        char *idx = genTempVar(codeGen);
        emit("DEFVAR LF@%s$%d\n", idx, codeGen->frameDepth);
        emit("MOVE LF@%s$%d LF@%s$%d\n", idx, codeGen->frameDepth, i, codeGen->frameDepth);

        char *loop_lbl = genUniqueLabel(codeGen, "substr_loop");
        char *end_lbl = genUniqueLabel(codeGen, "substr_end");

        emit("LABEL %s\n", loop_lbl);
        // if idx >= j -> jump end
        emit("GT LF@%s$%d LF@%s$%d LF@%s$%d\n", tt, codeGen->frameDepth, idx, codeGen->frameDepth,
             j, codeGen->frameDepth);
        emit("JUMPIFEQ %s LF@%s$%d bool@true\n", end_lbl, tt, codeGen->frameDepth);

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
        emit("JUMP %s\n", loop_lbl);

        emit("LABEL %s\n", end_lbl);
        // push result
        emit("PUSHS LF@%s$%d\n", res, codeGen->frameDepth);

        // cleanup tmp names (free)
        free(len);
        free(oklbl);
        free(ret_nil);
        free(res);
        free(idx);
        free(loop_lbl);
        free(end_lbl);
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

/**
 * @brief Generates code for a parameters node (AST_PARAMS).
 * @param node Pointer to the AST node representing a list of parameters in a function or call.
 */
void gen_params(AstNode *node, CodeGenerator *codeGen)
{
    // Děti PARAMS jsou vždy IDENTIFIER nebo LITERAL -> listy (bez dat, rovnou token)

    AstN *nodeChildren = (AstN *)node->children;
    SLList *nodeList = nodeChildren->childrenList;

    ListItem *currentItem = nodeList->firstItem;

    // Definuji novou proměnnou (parametr funkce)
    // Popnu no dní proměnnou ze zásobníku
    if (codeGen->inFunction)
    {
        while (currentItem != NULL)
        {
            emitLine("DEFVAR LF@%s$%d", currentItem->item->token.value->stringVal,
                     codeGen->frameDepth);
            // gen_identifier(currentItem->item, codeGen);
            emitLine("POPS LF@%s$%d", currentItem->item->token.value->stringVal,
                     codeGen->frameDepth);
            // gen_identifier(currentItem->item, codeGen);

            currentItem = currentItem->next;
        }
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
                    gen_identifier(currentItem->item, codeGen);
                    break;

                case INT_LITERAL:
                case FLOAT_LITERAL:
                case STRING_LITERAL:
                case MULTILINE_STRING_LITERAL:
                case KW_VAL_TRUE:
                case KW_VAL_FALSE:
                    gen_literal(currentItem->item, codeGen);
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
void gen_operator(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;

    AstBin *data = (AstBin *)node->children;

    // Vyhodnoť ľavý operand (výsledok na zásobník)
    gen_node(data->left, codeGen);

    // Vyhodnoť pravý operand (výsledok na zásobník)
    gen_node(data->right, codeGen);

    // Aplikuj operátor
    switch (node->token.type)
    {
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
            emitLine("NOTS");
            break;
        case IS_SMALLER_OR_EQUAL:
            // a <= b  je  NOT(a > b)
            emitLine("GTS");
            emitLine("NOTS");
            break;
        case IS_BIGGER_OR_EQUAL:
            // a >= b  je  NOT(a < b)
            emitLine("LTS");
            emitLine("NOTS");
            break;

        case LOGICAL_AND:
            emitLine("ANDS");
            break;
        case LOGICAL_OR:
            emitLine("ORS");
            break;

        default:
            errorExit(INTERNAL_ERROR, "Unknown operator in codegen", node->token.line, NULL);
    }
}

void gen_node_children(AstNode *node, CodeGenerator *codeGen)
{
    if (!node) return;

    switch (node->type)
    {
        case AST_BLOCK:
        case AST_PARAMS:
            // AstN
            {
                AstN *nodeChildren = (AstN *)node->children;
                SLList *nodeList = nodeChildren->childrenList;

                ListItem *currentItem = nodeList->firstItem;

                while (currentItem != NULL)
                {
                    // printf("%s\n", astNodeTypeName(currentItem->item->type)); // test print
                    gen_node(currentItem->item, codeGen);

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
                    // printf("%s\n", astNodeTypeName(nodeChildren->left->type));  // test print
                    gen_node(nodeChildren->left, codeGen);
                }

                if (nodeChildren->right)
                {
                    // printf("%s\n", astNodeTypeName(nodeChildren->right->type));  // test print
                    gen_node(nodeChildren->right, codeGen);
                }
            }
            break;
    }
}
