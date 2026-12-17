#include <wchar.h>
#include <assert.h>
#include <stdio.h>
#include "search.h"
int main(void){
 wchar_t q[64];trimQuery(q,L"   HEAD  ");assert(!wcscmp(q,L"HEAD"));
 assert(collectionNameMatches(L"Head Studies",q));
 assert(collectionNameMatches(L"General Exercises",L"exer"));
 assert(collectionNameMatches(L"Escultura de Ação",L"ACAO"));
 assert(collectionNameMatches(L"MAÇÃ",L"maca"));
 assert(collectionNameMatches(L"Ma\x0063\x0327\x0061\x0303",L"MACA"));
 assert(!collectionNameMatches(L"Mannequins",L"head"));
 assert(!collectionNameMatches(L"head",L"head study"));
 assert(!collectionNameMatches(L"",L"head"));
 assert(collectionNameMatches(L"Escultura",L""));
 trimQuery(q,L" \t ");assert(!*q);

 assert(fileNameMatches(L"C:\\Studies\\Scan_Woman_Bikini_001.ztl",L"bikini"));
 assert(!fileNameMatches(L"C:\\Bikini\\Knight.ztl",L"bikini"));
 assert(fileNameMatches(L"C:\\Art\\01234567890123456789012345678901234567890123456789012345678901234567890_Bikini.ztl",L"bikini"));
 puts("Search matching tests passed");
}
