#pragma once
#include "Editor/GraphPlayer.h"

typedef struct RGP_GraphFordFulkersonData_s RGP_GraphFordFulkersonData_t;

//will auto stop at the end of the parkour
void RGP_GraphPlayerStartFordFulkerson(RGP_EditorScene_t* scene, RGP_GraphPlayerInfo_t* info);
void RGP_GraphPlayerStopFordFulkerson(RGP_GraphPlayerData_t* data);

RGP_GraphPlayerData_t* RGP_GraphPlayerFordFulkersonCreateData(RGP_EditorScene_t* scene, RGP_GraphPlayerInfo_t* info);
void RGP_GraphPlayerFordFulkersonDestroyData(RGP_GraphPlayerData_t* data);

void RGP_GraphPlayerFordFulkersonInit(RGP_GraphPlayerData_t* data);
void RGP_GraphPlayerFordFulkersonUpdate(RGP_GraphPlayerData_t* data);
void RGP_GraphPlayerFordFulkersonShutdown(RGP_GraphPlayerData_t* data);
