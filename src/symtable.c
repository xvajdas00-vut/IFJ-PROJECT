/**
 * @file symtable.c
 * @author Ondrej Prazak (xprazao00)
 * @brief symtable for IFJcode25
 *
 * @copyright Copyright (c) 2025
 *
 */

#include "symtable.h"

#include "utils.h"

struct Symbol *const TOMBSTONE = (struct Symbol *)1;

/**
 * @brief Creates (Hashtable *) of size
 *
 * @param size size of table
 * @return HashTable*
 */
HashTable *createSymTable(int size)
{
    HashTable *ht = malloc(sizeof(HashTable));
    if (!ht)
    {
        fprintf(stderr, "Allocation error\n");
        exit(1);
    }

    ht->size = size;
    ht->currentSize = 0;
    ht->table = calloc(size, sizeof(Symbol *));
    if (!ht->table)
    {
        fprintf(stderr, "Allocation error\n");
        free(ht);
        exit(1);
    }

    return ht;
}

/**
 * @brief Doubles capacity of Hashtable
 *
 * @param ht hashtable
 * @return int
 */
int symtableDoubleCapacity(HashTable *ht)
{
    int newSize = ht->size * 2;

    Symbol **newTable = calloc(newSize, sizeof(Symbol *));
    if (!newTable)
    {
        fprintf(stderr, "Allocation error\n");
        free(ht->table);
        exit(1);
    }

    for (int i = 0; i < ht->size; i++)
    {
        Symbol *sym = ht->table[i];
        if (sym != NULL && sym != TOMBSTONE)  // rehash valid symbols
        {
            unsigned int index = getHash(sym->name, newSize);

            while (newTable[index] != NULL)
            {
                index = (index + 1) % newSize;
            }
            newTable[index] = sym;
        }
    }

    free(ht->table);

    ht->table = newTable;
    ht->size = newSize;

    return 0;
}

/**
 * @brief Get hash for a given string
 *
 * @param str receive hash for this string
 * @param size Specifies modulo of hash
 * @return int
 */
int getHash(char *str, int size)
{
    unsigned long hash = 5381;
    char c;
    while ((c = *str++))
    {
        hash = ((hash << 5) + hash) + c;  // hash * 33 + c
    }

    return (unsigned int)(hash % size);
}

/**
 * @brief Insert/Update given symbol
 *
 * @param ht hashtable
 * @param sym symbol to Insert/Update
 * @return int
 */
int symtableInsertSymbol(HashTable *ht, Symbol *sym)
{
    if (!sym || !sym->name)
    {
        return -1;
    }

    if (ht->currentSize + 1 > ht->size * 0.7)
    {
        if (symtableDoubleCapacity(ht) != 0)
        {
            return -1;
        }
    }

    unsigned int index = getHash(sym->name, ht->size);

    for (int i = 0; i < ht->size; i++)
    {
        unsigned int try = (index + i) % ht->size;

        if (ht->table[try] == NULL || ht->table[try] == TOMBSTONE)  // insert
        {
            ht->table[try] = sym;
            ht->currentSize++;
            return 0;
        }

        if (strcmp(ht->table[try]->name, sym->name) == 0)  // update
        {
            updateSymbol(ht->table[try], sym);
            return 0;
        }
    }

    return -1;
}

/**
 * @brief Delete and Unallocate given hashtable
 *
 * @param ht hashtable
 * @return int
 */
int symtableDeleteTable(HashTable *ht)
{
    if (ht == NULL)
    {
        return -1;
    }

    for (int i = 0; i < ht->size; i++)
    {
        if (ht->table[i] != NULL && ht->table[i] != TOMBSTONE)  // free valid pointers
        {
            freeSymbol(ht->table[i]);
        }
    }

    free(ht->table);
    free(ht);

    return 0;
}

/**
 * @brief Delete and Unallocate given symbol
 *
 * @param ht hashtable
 * @param name Delete symbol with this name
 * @return int
 */
int symtableDeleteSymbol(HashTable *ht, char *name)
{
    if (ht == NULL || !name)
    {
        return 1;
    }

    unsigned int index = getHash(name, ht->size);

    for (int i = 0; i < ht->size; i++)
    {
        unsigned int try = (index + i) % ht->size;

        if (ht->table[try] == NULL)  // not found
        {
            return 1;
        }

        if (ht->table[try] == TOMBSTONE)  // can be found deeper
        {
            continue;
        }

        if (strcmp(ht->table[try]->name, name) == 0)  // found
        {
            freeSymbol(ht->table[try]);
            ht->table[try] = TOMBSTONE;
            ht->currentSize--;
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Update Symbol values
 *
 * @param dest input new values here
 * @param source get new values from here
 */
void updateSymbol(Symbol *dest, Symbol *source)
{
    if (dest != NULL && source != NULL)
    {
        dest->kind = source->kind;
        dest->lineOfCode = source->lineOfCode;
        dest->numOfParams = source->numOfParams;
        dest->scopeID = source->scopeID;
        dest->expressionType = source->expressionType;
    }
}

/**
 * @brief Update Symbol->kind
 *
 * @param dest input new value here
 * @param kind new Kind
 */
void updateSymbolKind(Symbol *dest, ExprType type)
{
    if (dest != NULL)
    {
        dest->expressionType = type;
    }
}

/**
 * @brief Update Symbol->type
 *
 * @param dest input new value here
 * @param type new type
 */
void updateSymbolType(Symbol *dest, ExprType type)
{
    if (dest != NULL)
    {
        dest->expressionType = type;
    }
}

/**
 * @brief Update Symbol->num_of_params
 *
 * @param dest input new value here
 * @param numOfParams new nums_of_params
 */
void updateSymbolParamsCount(Symbol *dest, int numOfParams)
{
    if (dest != NULL)
    {
        dest->numOfParams = numOfParams;
    }
}

/**
 * @brief Update Symbol->line_of_code
 *
 * @param dest input new value here
 * @param lineOfCode new lineOfCode
 */
void updateSymbolLineOfCode(Symbol *dest, int lineOfCode)
{
    if (dest != NULL)
    {
        dest->lineOfCode = lineOfCode;
    }
}

char *getUniqueName(char *name, int scopeID)
{
    size_t newAllocation = strlen(name) + 1 /* '_' */ + 11 /* int(decimal size) */ + 1 /* '\0' */;

    char *newName = malloc(newAllocation);
    if (!newName)
    {
        fprintf(stderr, "Allocation failed\n");
        return NULL;
    }

    sprintf(newName, "%s_%d", name, scopeID);

    return newName;
}

/**
 * @brief Creates a new Symbol
 *
 * @param name
 * @param type
 * @param kind
 * @param scope
 * @param lineOfCode
 * @param numOfParams
 * @return Symbol*
 */
Symbol *createSymbol(char *name, ExprType type, SymbolKind kind, int scopeID, int lineOfCode,
                     int numOfParams)
{
    Symbol *new = malloc(sizeof(Symbol));
    if (new == NULL)
    {
        fprintf(stderr, "Allocation error\n");
        exit(1);
    }

    new->name = getUniqueName(name, scopeID);
    new->expressionType = type;
    new->kind = kind;
    new->scopeID = scopeID;
    new->lineOfCode = lineOfCode;
    new->numOfParams = numOfParams;

    return new;
}

/**
 * @brief Delete and Unallocate given symbol
 *
 * @param symbol Delete this symbol
 */
void freeSymbol(Symbol *symbol)
{
    if (symbol != NULL)
    {
        free(symbol->name);
        free(symbol);
    }
}
