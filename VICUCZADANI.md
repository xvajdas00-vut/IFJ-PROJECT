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

() {} BRACK
### Gramatika WIP


    <program>       :: <class_dec> EOF
    <class_dec>     :: KW_CLASS IDENTIFIER  <block>

    <st_list>       :: { <statement> } // 0 nebo vicekrat

    <statement>     :: <ifj>
    <statement>     :: <block>
    <statement>     :: <return>
    <statement>     :: <fun_dec>
    <statement>     :: <if_stmt>
    <statement>     :: <var_dec>
    <statement>     :: <var_assign>
    <statement>     :: <fun_call>
    <statement>     :: <while>

    <fun_dec>       :: KW_STATIC IDENTIFIER fun_dec_tail
    <fun_dec_tail>  :: LPAR <params> RPAR <block> 
    <fun_dec_tail>  :: KW_ASSIGN LPAR <params> RPAR <block>
    <fun_dec_tail>  :: <block>

    <fun_call>      :: IDENTIFIER LPAR <term> {, <term>} RPAR EOL

    <identifier_stmt> :: IDENTIFIER <fun_call_tail>
    <id_stmt_tail> :: LPAR <exp> {, exp} RPAR EOL 

    <params>        :: <id> <params_prime> | epsilon
    <params_prime>  :: , <id> <params_prime> | epsilon

    <block>         :: LCURL EOL <st_list>  RCURLY EOL
    
    <var_dec>       :: KW_VAR <id> EOL
    <var_assign>    :: <id> KW_ASSIGN <exp> EOL

    <ifj>           :: KW_IFJ DOT <fun_call>
                     | KW_IFJ EOL DOT <funcall>

    <return>        :: KW_RETURN <exp> EOL | KW_RETURN EOL

    <if_stmt>       :: KW_IF LPAR <exp> RPAR <block> <else_if_stmt>
    
    <else_if_stmt>  :: KW_ELSE_IF LPAR <exp> RPAR <block> <else_stmt>
    <else_if_stmt>  :: <else_stmt>
    
    <else_stmt>     :: KW_ELSE <block> | epsilon
    
    <while>         :: KW_WHILE LPAR <exp> RPAR <block>

    <exp>           :: {precedence_table}
    
    <id>            :: IDENTIFIER
    <id>            :: GLOBAL_IDENTFIER

    <term>          :: IDENTIFIER
                        | GLOBAL_IDENTIFIER,
                        | INT_LITERAL
                        | FLOAT_LITERAL,
                        | STRING_LITERAL,
                        | MULTILINE_STRING_LITERAL,