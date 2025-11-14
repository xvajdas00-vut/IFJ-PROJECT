/**
 * @file codegen.h
 * @author Martin Dolníček (xdolnim00)
 * @brief Code generator for Ifjcode25 from Abstract Syntax Tree
 * @version 0.1
 * @date 2025-10-29
 *
 * @copyright Copyright (c) 2025
 *
 */

#include "codegen.h"

#include <string.h>

#include "utils.h"

/**
 * @brief Start generating output code.
 * @param astRoot Pointer to initialised AST node representing root node of AST.
 */
void generate(AstNode *astRoot)
{
    printf("\nGENERATE IFJCODE25\n\n");
    // AstRoot odkazuje na class Program (jediná class celého souboru?)
    gen_node(astRoot);
}

/**
 * @brief Dispatches code generation for a given AST node.
 * @param node Pointer to the AST node to be processed.
 */
void gen_node(AstNode *node)
{
    switch (node->type)
    {
        case AST_CLASS_DEC:
            gen_class_dec(node);
            break;
        case AST_FUN_DEC:
            gen_fun_dec(node);
            break;
            
        case AST_VAR_DEC:
            gen_var_dec(node);
            break;
            
        case AST_VAR_ASSIGN:
            gen_var_assign(node);
            break;
            
        case AST_RETURN:
            gen_return(node);
            break;
            
        case AST_BLOCK:
            gen_block(node);
            break;
            
        case AST_IF_STMT:
            gen_if_stmt(node);
            break;
            
        case AST_ELSE_STMT:
            gen_else_stmt(node);
            break;
            
        case AST_IFJ:
            gen_ifj(node);
            break;
            
        case AST_FUN_CALL:
            gen_fun_call(node);
            break;
            
        case AST_OPERATOR:
            gen_operator(node);
            break;
            
        case AST_LITERAL:
            gen_literal(node);
            break;
            
        case AST_IDENTIFIER:
            gen_identifier(node);
            break;

        default:
            break;
    }
}

/**
 * @brief Generates code for a class declaration node (AST_CLASS_DEC).
 * @param node Pointer to the AST node representing a class declaration.
 */
void gen_class_dec(AstNode *node)
{
    SLList *childNodesList = ((AstN *)node->data)->stmtList;
    printf("%ld\n", childNodesList->count);

    ListItem *childItem = childNodesList->firstItem;
    AstNode *childNode = childItem->item;

    if (astNodeTypeName(childNode->type))
    {
        printf("Node type is UNKNOWN\n");
    }
    else
    {
        printf("%s\n", astNodeTypeName(childNode->type));
    }

    int prefix[100] = {0};  // max tree depth 100
    printASTTree(node, 0, 0, prefix);
}

/**
 * @brief Generates code for a variable declaration node (AST_VAR_DEC).
 * @param node Pointer to the AST node representing a variable declaration.
 */
void gen_var_dec(AstNode *node);

/**
 * @brief Generates code for a variable assignment node (AST_VAR_ASSIGN).
 * @param node Pointer to the AST node representing a variable assignment.
 */
void gen_var_assign(AstNode *node);

/**
 * @brief Generates code for a return statement node (AST_RETURN).
 * @param node Pointer to the AST node representing a return statement.
 */
void gen_return(AstNode *node);

/**
 * @brief Generates code for a literal node (AST_LITERAL).
 * @param node Pointer to the AST node representing a literal value (int, float, string, bool,
 * etc.).
 */
void gen_literal(AstNode *node);

/**
 * @brief Generates code for a type node (AST_TYPE).
 * @param node Pointer to the AST node representing a data type.
 */
void gen_type(AstNode *node);

/**
 * @brief Generates code for an identifier node (AST_IDENTIFIER).
 * @param node Pointer to the AST node representing an identifier (variable, function, etc.).
 */
void gen_identifier(AstNode *node);

/**
 * @brief Generates code for a function declaration node (AST_FUN_DEC).
 * @param node Pointer to the AST node representing a function declaration.
 */
void gen_fun_dec(AstNode *node);

/**
 * @brief Generates code for a function setter node (AST_FUN_SET).
 * @param node Pointer to the AST node representing a setter function.
 */
void gen_fun_set(AstNode *node);

/**
 * @brief Generates code for a function getter node (AST_FUN_GET).
 * @param node Pointer to the AST node representing a getter function.
 */
void gen_fun_get(AstNode *node);

/**
 * @brief Generates code for a function call node (AST_FUN_CALL).
 * @param node Pointer to the AST node representing a function call.
 */
void gen_fun_call(AstNode *node);

/**
 * @brief Generates code for an if statement node (AST_IF_STMT).
 * @param node Pointer to the AST node representing an if statement.
 */
void gen_if_stmt(AstNode *node);

/**
 * @brief Generates code for an if-else statement node (AST_IF_ELSE_STMT).
 * @param node Pointer to the AST node representing an if-else statement.
 */
void gen_if_else_stmt(AstNode *node);

/**
 * @brief Generates code for an else statement node (AST_ELSE_STMT).
 * @param node Pointer to the AST node representing an else statement.
 */
void gen_else_stmt(AstNode *node);

/**
 * @brief Generates code for an IFJ built-in function node (AST_IFJ).
 * @param node Pointer to the AST node representing an IFJ built-in function (e.g., Ifj.write).
 */
void gen_ifj(AstNode *node);

/**
 * @brief Generates code for a block node (AST_BLOCK).
 * @param node Pointer to the AST node representing a block of statements.
 */
void gen_block(AstNode *node);

/**
 * @brief Generates code for a parameters node (AST_PARAMS).
 * @param node Pointer to the AST node representing a list of parameters in a function or call.
 */
void gen_params(AstNode *node);

/**
 * @brief Generates code for an operator node (AST_OPERATOR).
 * @param node Pointer to the AST node representing an operator (+, -, *, /, <, >, etc.).
 */
void gen_operator(AstNode *node);
