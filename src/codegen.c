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

    AstBin* data = (AstBin*)node->data;
    AstNode* left = data->left;   // Identifier
    AstNode* right = data->right; // Expression
    
    // Najprv vyhodnoť výraz (výsledok bude na zásobníku)
    gen_node(right, codeGen);
    
    if (left->token.type == GLOBAL_IDENTIFIER)
    {
        emitLine("POPS GF@%s", left->token.value->stringVal);
    }
    else
    {
        emitLine("POPS LF@%s$%d", left->token.value->stringVal, 
                 codeGen->frameDepth);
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
    /*if (((AstBin *)node->data)->left->type == AST_PARAMS)
        funParamCount = ((AstN *)((AstBin *)node->data)->left->data)->stmtList->count;*/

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
    emitLine("\nPUSHS LF@%s$%d", ((AstBin *)node->data)->right->token.value->stringVal,
             codeGen->frameDepth);
    emitLine("POPS LF@%ret");  // ? nejsem si jistej ještě, ale v případě return a, se musí něco
                               // vrátit na zásobníku
    emitLine("POPFRAME");
    emitLine("RETURN");

    // NOTE: Zatím jsem tohle moc nepromyslel
    codeGen->inFunction = false;
    codeGen->frameDepth -= 1;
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
            char* str = node->token.value->stringVal;
            unsigned int len = strlen(str);
            
            // (worst case: každý znak = 4 znaky escaped)
            char* buffer = malloc(len * 4 + 1);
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
        emitLine("PUSHS LF@%s$%d", node->token.value->stringVal, 
                 codeGen->frameDepth);
    }
}

/**
 * @brief Generates code for a function setter node (AST_FUN_SET).
 * @param node Pointer to the AST node representing a setter function.
 */
void gen_fun_set(AstNode *node, CodeGenerator *codeGen);

/**
 * @brief Generates code for a function getter node (AST_FUN_GET).
 * @param node Pointer to the AST node representing a getter function.
 */
void gen_fun_get(AstNode *node, CodeGenerator *codeGen);

/**
 * @brief Generates code for a function call node (AST_FUN_CALL).
 * @param node Pointer to the AST node representing a function call.
 */
void gen_fun_call(AstNode *node, CodeGenerator *codeGen);

/**
 * @brief Generates code for an if statement node (AST_IF_STMT).
 * @param node Pointer to the AST node representing an if statement.
 */
void gen_if_stmt(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;
    
    AstBin* data = (AstBin*)node->data;
    
    char* labelEnd = genUniqueLabel(codeGen, "if_end");
    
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

/**
 * @brief Generates code for an IFJ built-in function node (AST_IFJ).
 * @param node Pointer to the AST node representing an IFJ built-in function (e.g., Ifj.write).
 */
void gen_ifj(AstNode *node, CodeGenerator *codeGen);

/**
 * @brief Generates code for a parameters node (AST_PARAMS).
 * @param node Pointer to the AST node representing a list of parameters in a function or call.
 */
void gen_params(AstNode *node, CodeGenerator *codeGen)
{
    // Děti PARAMS jsou vždy IDENTIFIER nebo LITERAL -> listy (bez dat, rovnou token)

    AstN *nodeChildren = (AstN *)node->data;
    SLList *nodeList = nodeChildren->stmtList;

    ListItem *currentItem = nodeList->firstItem;

    while (currentItem != NULL)
    {
        emitLine("DEFVAR LF@%s$%d", currentItem->item->token.value->stringVal, codeGen->frameDepth);
        emitLine("POPS LF@%s$%d", currentItem->item->token.value->stringVal, codeGen->frameDepth);

        currentItem = currentItem->next;
    }
}

/**
 * @brief Generates code for an operator node (AST_OPERATOR).
 * @param node Pointer to the AST node representing an operator (+, -, *, /, <, >, etc.).
 */
void gen_operator(AstNode *node, CodeGenerator *codeGen)
{
    if (node == NULL) return;
    
    AstBin* data = (AstBin*)node->data;
    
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
            errorExit(INTERNAL_ERROR, "Unknown operator in codegen", 
                     node->token.line, NULL);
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
                AstN *nodeChildren = (AstN *)node->data;
                SLList *nodeList = nodeChildren->stmtList;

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
                AstBin *nodeChildren = (AstBin *)node->data;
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
