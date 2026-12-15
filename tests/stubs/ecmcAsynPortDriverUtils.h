#pragma once
#include <cstdio>
inline int parseEcPath(const char* path,int* master,int* slave,char* alias,int* bit){
 return sscanf(path,"ec%d.s%d.%255[^.].%d",master,slave,alias,bit)!=4;
}
