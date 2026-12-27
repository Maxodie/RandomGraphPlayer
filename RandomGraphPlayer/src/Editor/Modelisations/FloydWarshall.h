#pragma once
#include "Editor/GraphPlayer.h"

typedef struct RGP_GraphFloydWarshallData_s RGP_GraphFloydWarshallData_t;

//will auto stop at the end of the parkour
void RGP_GraphPlayerStartFloydWarshall(RGP_EditorScene_t* scene, RGP_GraphPlayerInfo_t* info);
void RGP_GraphPlayerStopFloydWarshall(RGP_GraphPlayerData_t* data);

RGP_GraphPlayerData_t* RGP_GraphPlayerFloydWarshallCreateData(RGP_EditorScene_t* scene, RGP_GraphPlayerInfo_t* info);
void RGP_GraphPlayerFloydWarshallDestroyData(RGP_GraphPlayerData_t* data);

void RGP_GraphPlayerFloydWarshallInit(RGP_GraphPlayerData_t* data);
void RGP_GraphPlayerFloydWarshallUpdate(RGP_GraphPlayerData_t* data);
void RGP_GraphPlayerFloydWarshallShutdown(RGP_GraphPlayerData_t* data);
