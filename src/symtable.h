/**
 * @file symtable.h
 * @author Ondrej Prazak (xprazao00)
 * @brief symtable for IFJcode25
 *
 * @copyright Copyright (c) 2025
 *
 */

#define HT_SIZE 32

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern struct Symbol *const TOMBSTONE;

typedef enum
{
    // TYPE_STRING,
    // TYPE_INT,
    // TYPE_FLOAT,
    // TYPE_BOOL,
    TYPE_FUNC,
    TYPE_ARRAY,
    TYPE_CLASS,
    TYPE_VOID,
} TypeKind;

typedef enum
{
    SYM_VAR,
    SYM_PARAM,
    SYM_FUNC,
    SYM_CLASS,
    SYM_CONST,
} SymbolKind;

typedef struct Symbol
{
    char *name;
    TypeKind type;
    SymbolKind kind;
    int scope;
    int lineOfCode;
    int numOfParams;
} Symbol;

typedef struct HashTable
{
    Symbol **table;
    int size;
    int currentSize;
    int currentScopeID;
} HashTable;

/**
 * @brief Creates (Hashtable *) of size
 *
 * @param size size of table
 * @return HashTable*
 */
HashTable *createSymTable(int size);

/**
 * @brief Doubles capacity of Hashtable
 *
 * @param ht hashtable
 * @return int
 */
int symtableDoubleCapacity(HashTable *ht);

/**
 * @brief Get hash for a given string
 *
 * @param str receive hash for this string
 * @param size Specifies modulo of hash
 * @return int
 */
int getHash(char *str, int size);

/**
 * @brief Insert/Update given symbol
 *
 * @param ht hashtable
 * @param sym symbol to Insert/Update
 * @return int
 */
int symtableInsertSymbol(HashTable *ht, Symbol *sym);

/**
 * @brief Delete and Unallocate given hashtable
 *
 * @param ht hashtable
 * @return int
 */
int symtableDeleteTable(HashTable *ht);

/**
 * @brief Delete and Unallocate given symbol
 *
 * @param ht hashtable
 * @param name Delete symbol with this name
 * @return int
 */
int symtableDeleteSymbol(HashTable *ht, char *name);

/**
 * @brief Update Symbol values
 *
 * @param dest input new values here
 * @param src get new values from here
 */
void updateSymbol(Symbol *dest, Symbol *src);

/**
 * @brief Update Symbol->kind
 *
 * @param dest input new value here
 * @param kind new Kind
 */
void updateSymbolKind(Symbol *dest, TypeKind kind);

/**
 * @brief Update Symbol->type
 *
 * @param dest input new value here
 * @param type new type
 */
void updateSymbolType(Symbol *dest, TypeKind type);

/**
 * @brief Update Symbol->num_of_params
 *
 * @param dest input new value here
 * @param numOfParams new nums_of_params
 */
void updateSymbolParamsCount(Symbol *dest, int numOfParams);

/**
 * @brief Update Symbol->lineOfCode
 *
 * @param dest input new value here
 * @param lineOfCode new lineOfCode
 */
void updateSymbolLineOfCode(Symbol *dest, int lineOfCode);

/**
 * @brief Creates a new Symbol
 *
 * @param name Symbol->name
 * @param type Symbol->type
 * @param kind Symbol->kind
 * @param scope Symbol->scope
 * @param lineOfCode Symbol->lineOfCode
 * @param numOfParams Symbol->numOfParams
 * @return Symbol*
 */
Symbol *createSymbol(char *name, TypeKind type, SymbolKind kind, int scope, int lineOfCode,
                     int numOfParams);

/**
 * @brief Delete and Unallocate given symbol
 *
 * @param symbol Delete this symbol
 */
void freeSymbol(Symbol *symbol);
