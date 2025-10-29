# Vicuc zadani a zpracovani nekterych informaci

## Tokeny

### Typy tokenu

1. **KeyWords**
    - KW_CLASS
    - KW_IF
    - KW_ELSE
    - KW_IS
    - KW_VAL_NULL
    - KW_RETURN
    - KW_VAR
    - KW_WHILE
    - KW_IFJ
    - KW_STATIC
    - KW_IMPORT
    - KW_FOR
    - KW_TYPE_NUM
    - KW__TYPE_STRING
    - KW_TYPE_NULL
    - KW_TYPE_BOOL

2. **Others**
    - LPAR
    - RPAR
    - LCURLY
    - RCURLY
    - ASSIGN
    - DOT
    - EOF
    - EOL

3. **Arithmetic Operators**
    - PLUS
    - MINUS
    - MULTIPLY
    - DIVIDE

4. **Relation Operators**
    - IS_SMALLER
    - IS_BIGGER
    - IS_SMALLER_OR_EQUAL
    - IS_BIGGER_OR_EQUAL
    - IS_EQUAL
    - IS_NOT_EQUAL

5. **Identifiers**
    - IDENTIFIER
    - INT_LITERAL
    - FLOAT_LITERAL
    - STRING_LITERAL

### UNION
    - int
    - float
    - string
    - null
    - bool

## Scanner

    Token scanner(*file, *unsigned startPos)
    {

        Token x = findToken(string)
        return x
    }

    Token findToken(strnig)
    {
    }

    createToken()
    {
    }

    deleteToken()
    {
    }

## Parser

typedef struct ListItem
typedef struct SLList

typedef enum AstNodeType
typedef struct AstNodeStruct

typedef struct AstDataExpression
typedef struct AstDataIf
typedef struct AstDataBlock


### Gramatika WIP

    <program>       :: <import> EOL
    <import>        :: KW_IMPORT ID KW_FOR ID EOL
    <class_dec>     :: KW_CLASS id RCURL <st_list> RCURL EOF
    <st_list>       :: <statement> <st_list_prime> | epsilon 
    <st_list_prime> :: <statement> <st_list_prime> | epsilon
    <statement>     :: <fun_dec>
                        | <if_stmt>
                        | <elsestmt>
                        | <return> 
                        | <var_dec>

    <fun_dec>       :: KW_STATIC ID fun_dec_tail
    <fun_dec_tail>  :: LPAR <params> RPAR LCURL 
                        | LCURL EOL 
                        | KW_ASSIGN LPAR <params> RPAR LCURL EOL
    <params>        :: ID <params_prime> 
                        | epsilon
    <params_prime>  :: , ID <params_prime> 
                        | epsilon
    <fun_cal>       :: ID 
    <return>        :: KW_RETURN return_prime
    <return_prime>  :: epsilon 
                        | INT_LITERAL 
                        | ID 
                        | STRING_LITERAL
    <if>            :: LPAR <exp> RPAR LCURL EOL <st_list> RCURL EOL <else>
    <else>          :: RCURL EOL <st_list> RCURL EOL 
                        | epsilon
    <exp>           :: <term> <exp_tail>
    <exp_tail>      :: + <term> <exp_tail> 
                        | - <term> <exp_tail>
    <term>          :: <factor> <term_tail> 
                        | <factor> <term_tail>
    <term_tail>     :: * <factor> <term_tail> 
                        | / <factor> <term_tail> |epsilon
    <factor>        :: ID 
                        | STRING_LITERAL 
                        | BOOL_LITERAL 
                        | FLOAT_LITERAL 
                        | etc
