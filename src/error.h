/**
 * Projekt: Prekladač jazyka IFJ26
 * Súbor: error.h
 * Autor: Lupták Marek xluptam00
 */

#pragma once

// ErrorCode definition
typedef enum {
  ERR_OK = 0,
  ERR_LEX = 1,
  ERR_SYNTAX = 2,
  ERR_SEM_UNDEFINED = 3,
  ERR_SEM_REDEFINED = 4,
  ERR_SEM_PRM_COUNT = 5,
  ERR_SEM_TYPE_COMPATIBLE = 6,
  ERR_SEM_ELSE = 7,
  ERR_INTERNAL = 99
} ErrorCode;

// Exit with error function
void error_exit(ErrorCode code, const char *message);
