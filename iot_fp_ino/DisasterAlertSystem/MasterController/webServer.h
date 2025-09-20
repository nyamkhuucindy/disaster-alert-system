#pragma once
#include <WebServer.h>

extern WebServer server;

void handleGetBoards();
void handleGetBoard();
void handleUpdateThreshold();
void handleOptions();
void setCORS();
