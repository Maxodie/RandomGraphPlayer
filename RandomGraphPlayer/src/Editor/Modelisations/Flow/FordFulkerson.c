#include "Editor/Modelisations/Flow/FordFulkerson.h"
#include "Editor/GraphData.h"
#include "Editor/Modelisations/BasicBFS.h"
#include "Utils/List.h"

struct RGP_GraphFordFulkersonData_s
{
    pthread_mutex_t mtx;
    RGP_GraphPointID_t* pred;
    int32_t maxFlow;
    int32_t minArcFlow;
    Bool canContinue;
    Bool isProcessing;
};

void RGP_GraphPlayerStartFordFulkerson(RGP_EditorScene_t* scene, RGP_GraphPlayerInfo_t* info)
{
    RGP_GraphPlayerData_t* data = RGP_GraphPlayerFordFulkersonCreateData(scene, info);

    RGP_GraphPlayerSetupWorker(
            data,
            (RGP_RoutineFunc_t)RGP_GraphPlayerFordFulkersonInit,
            (RGP_RoutineFunc_t)RGP_GraphPlayerFordFulkersonUpdate,
            (RGP_RoutineFunc_t)RGP_GraphPlayerFordFulkersonShutdown
        );
}

void RGP_GraphPlayerStopFordFulkerson(RGP_GraphPlayerData_t* data)
{
    RGP_GraphPlayerMarkAsFinished(data);
    RGP_LOG_TRACE("Ford Fulkerson stopped");
}

RGP_GraphPlayerData_t* RGP_GraphPlayerFordFulkersonCreateData(RGP_EditorScene_t* scene, RGP_GraphPlayerInfo_t* info)
{
    RGP_GraphFordFulkersonData_t* data = malloc(sizeof(*data));
    RGP_ASSERT(data != NULL, "failed to allocate data for traversal");

    RGP_GraphPlayerData_t* traversal = RGP_GraphPlayerCreate(scene);
    pthread_mutex_init(&data->mtx, NULL);

    RGP_GraphPlayerInit(traversal, info, data);

    return traversal;
}

void RGP_GraphPlayerFordFulkersonDestroyData(RGP_GraphPlayerData_t* data)
{
    RGP_ASSERT(data != NULL, "data should not be NULL");

    RGP_GraphFordFulkersonData_t* ffData = data->userData;

    RGP_GraphPlayerShutdown(data);

    pthread_mutex_destroy(&ffData->mtx);
    free(ffData);

    RGP_GraphPlayerDestroy(data);
}

void RGP_GraphPlayerFordFulkersonInit(RGP_GraphPlayerData_t* data)
{
    RGP_GraphPoint_t* startPoint = &data->ctx->graphPoints[0];
    RGP_ASSERT(startPoint != NULL, "failed to retreive the first point");

    RGP_GraphFordFulkersonData_t* ffData = data->userData;
    ffData->canContinue = 1;
    ffData->maxFlow = 0;
    ffData->isProcessing = 0;
    ffData->maxFlow = 0;

    RGP_LOG_TRACE("Ford Fulkerson started");
}

static void RGP_GraphPlayerFordFulkersonUpdateArcOpenState(RGP_GraphPlayerData_t* data)
{
    RGP_ASSERT(data != NULL, "data should not be NULL");
    for(int32_t i = 0; i < data->ctx->arcCount; ++i)
    {
        int32_t flow = data->ctx->arcs[i].valueB - data->ctx->arcs[i].valueA;
        data->ctx->arcs[i].isOpen = flow > 0;
    }
}

static void RGP_GraphPlayerFordFulkersonOnBfsFinished(RGP_GraphPlayerData_t* data)
{
    RGP_ASSERT(data != NULL, "data should not be NULL");

    RGP_GraphBfsData_t* bfsData = data->userData;
    RGP_GraphFordFulkersonData_t* ffData = data->externData;
    Bool* visited = RGP_GraphPlayerBfsGetVisited(bfsData);
    RGP_GraphPointID_t* pred = RGP_GraphPlayerBfsGetPred(bfsData);

    RGP_GraphPointID_t* pathList = RGP_ListInit(data->ctx->pointCount, *pathList);
    Bool success = 1;

    pthread_mutex_lock(&ffData->mtx);
    ffData->pred = pred;
    int32_t minFlow = INT32_MAX;

    if(visited[data->ctx->pointCount - 1])
    {
        RGP_GraphFindPathByPred(data->ctx, pred, pathList, data->ctx->graphPoints[data->ctx->pointCount - 1].id);
        int32_t count = RGP_ListGetCount(pathList);

        for(int32_t i = count - 1; i > 0; --i)
        {
            RGP_GraphPoint_t* pStart = RGP_GraphGetPointByID(data->ctx, pathList[i]);
            RGP_GraphPoint_t* pEnd = RGP_GraphGetPointByID(data->ctx, pathList[i - 1]);
            RGP_GraphArc_t* arc = RGP_GraphGetArcFromAToB(data->ctx, pStart->id, pEnd->id);
            int32_t arcFlow = arc->valueB - arc->valueA;
            if(arcFlow == 0)
            {
                minFlow = arcFlow;
                success = 0;
                break;
            }
            else if(arcFlow < minFlow)
            {
                minFlow = arcFlow;
            }
        }
        RGP_LOG_TRACE("sink visited by the bfs");

        if(success)
        {
            ffData->canContinue = 1;
        }
        else
        {
            ffData->isProcessing = 0;
        }

        ffData->minArcFlow = minFlow;
    }
    else
    {
        ffData->isProcessing = 0;
    }

    pthread_mutex_unlock(&ffData->mtx);

    RGP_ListDelete(pathList);
}

static void RGP_GraphPlayerProcessAdditionalInfo(RGP_GraphPlayerData_t* data)
{
    RGP_GraphFordFulkersonData_t* ffData = data->userData;

    if(ffData->canContinue == 0 && ffData->isProcessing == 0)
    {
        RGP_StringFormat(data->additionalInfo, RGP_GRAPH_PLAYER_INFO_LEN, "total flow:%d", ffData->maxFlow);
    }
    else
    {
        RGP_StringFormat(data->additionalInfo, RGP_GRAPH_PLAYER_INFO_LEN, "Last flow:%d", ffData->minArcFlow);
    }
}

static void RGP_GraphPlayerFordFulkersonIterate(RGP_GraphPlayerData_t* data)
{
    RGP_GRAPH_PLAYER_DELAYED_ITERATION_START
    {
    RGP_GraphFordFulkersonData_t* ffData = data->userData;

        RGP_GraphPlayerProcessAdditionalInfo(data);

        pthread_mutex_lock(&ffData->mtx);

        if(ffData->canContinue == 1 && ffData->isProcessing == 0)
        {
            RGP_GraphPlayerInfo_t info =
            {
                .scene = data->ctx,
                .defaultArcColor = &data->defaultArcColor,
                .markedArcColor = &data->markedArcColor,
                .defaultPointColor = &data->defaultPointColor,
                .currentItPointColor = &data->currentItPointColor,
                .onEndCallback = RGP_GraphPlayerFordFulkersonOnBfsFinished,
                .name = RGP_GRAPH_PLAYER_BELLMANFORD_NAME,
                .updateDelay = data->defaults.updateDelay,
                .externData = ffData,
            };
            RGP_GraphPlayerStartBfs(data->ctx, &info);
            ffData->canContinue = 0;
            ffData->isProcessing = 1;
        }

        if(ffData->canContinue == 1 && ffData->isProcessing == 1)
        {
            ffData->isProcessing = 0;

            RGP_GraphResetColor(data->ctx);

            ffData->maxFlow += ffData->minArcFlow;

            int32_t count = RGP_ListGetCount(data->ctx->graphPoints);
            RGP_GraphPointID_t pointA = data->ctx->graphPoints[count - 1].id;//sink
            RGP_GraphPointID_t pointB = RGP_GRAPH_INVALID_ID;
            while(pointA != RGP_GRAPH_INVALID_ID)//source
            {
                int32_t pointAit = RGP_GraphGetPointItByID(data->ctx, pointA);
                pointB = ffData->pred[pointAit];

                RGP_GraphArc_t* backwardArc = RGP_GraphGetArcFromAToB(data->ctx, pointA, pointB);
                if(backwardArc != NULL && backwardArc->valueA > 0)
                {
                    backwardArc->valueA -= ffData->minArcFlow;
                }

                RGP_GraphArc_t* forwardArc = RGP_GraphGetArcFromAToB(data->ctx, pointB, pointA);
                if(forwardArc != NULL)
                {
                    forwardArc->valueA += ffData->minArcFlow;
                }

                pointA = ffData->pred[pointAit];
            }
            RGP_GraphPlayerFordFulkersonUpdateArcOpenState(data);
        }

        if(ffData->canContinue == 0 && ffData->isProcessing == 0)
        {
            RGP_GraphResetColor(data->ctx);
            for(int32_t i = 0; i < data->ctx->arcCount; ++i)
            {
                RGP_GraphArc_t* arc = &data->ctx->arcs[i];
                if(arc->valueA > 0)
                {
                    RGP_GraphPlayerOverstateArc(data, arc->id);
                }
            }

            RGP_GraphPlayerStopFordFulkerson(data);
        }

        pthread_mutex_unlock(&ffData->mtx);
    }
    RGP_GRAPH_PLAYER_DELAYED_ITERATION_END
}

void RGP_GraphPlayerFordFulkersonUpdate(RGP_GraphPlayerData_t* data)
{
    RGP_GraphPlayerSecureUpdate(data, RGP_GraphPlayerFordFulkersonIterate);
}

void RGP_GraphPlayerFordFulkersonShutdown(RGP_GraphPlayerData_t* data)
{
    RGP_GraphPlayerFordFulkersonDestroyData(data);
}
