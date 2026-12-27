#include "Editor/Modelisations/FloydWarshall.h"
#include "Editor/GraphData.h"

struct RGP_GraphFloydWarshallData_s
{
    RGP_GraphPointID_t* pred;
    int32_t* dist;
    int32_t k, i, j;
};

void RGP_GraphPlayerStartFloydWarshall(RGP_EditorScene_t* scene, RGP_GraphPlayerInfo_t* info)
{
    RGP_GraphPlayerData_t* data = RGP_GraphPlayerFloydWarshallCreateData(scene, info);

    RGP_GraphPlayerSetupWorker(
            data,
            (RGP_RoutineFunc_t)RGP_GraphPlayerFloydWarshallInit,
            (RGP_RoutineFunc_t)RGP_GraphPlayerFloydWarshallUpdate,
            (RGP_RoutineFunc_t)RGP_GraphPlayerFloydWarshallShutdown
        );
}

static void RGP_GraphPlayerProcessWeight(RGP_GraphPlayerData_t* data)
{
    RGP_GraphFloydWarshallData_t* fwData = data->userData;
    int32_t maxDist = 0;

    for(int32_t j = 0; j < data->ctx->pointCount; ++j)
    {
        for(int32_t i = 0; i < data->ctx->pointCount; ++i)
        {
            if(fwData->pred[i * data->ctx->pointCount + j] != RGP_GRAPH_INVALID_ID)
            {
                if(fwData->dist[i * data->ctx->pointCount + j] > maxDist)
                {
                    maxDist = fwData->dist[i * data->ctx->pointCount + j];
                }
            }
        }
    }

    RGP_StringFormat(data->additionalInfo, RGP_GRAPH_PLAYER_INFO_LEN, "max dist:%d", maxDist);
}

void RGP_GraphPlayerStopFloydWarshall(RGP_GraphPlayerData_t* data)
{
    RGP_GraphPlayerMarkAsFinished(data);
    RGP_LOG_TRACE("Floyd-Warshall stopped");
}

RGP_GraphPlayerData_t* RGP_GraphPlayerFloydWarshallCreateData(RGP_EditorScene_t* scene, RGP_GraphPlayerInfo_t* info)
{
    RGP_GraphFloydWarshallData_t* data = malloc(sizeof(*data));
    RGP_ASSERT(data != NULL, "failed to allocate data for traversal");

    RGP_GraphPlayerData_t* traversal = RGP_GraphPlayerCreate(scene);
    data->pred = RGP_ListInit(scene->pointCount * scene->pointCount, *data->pred);
    data->dist = RGP_ListInit(scene->pointCount * scene->pointCount, *data->dist);
    data->k = 0;
    data->i = 0;
    data->j = 0;

    RGP_GraphPlayerInit(traversal, info, data);

    return traversal;
}

void RGP_GraphPlayerFloydWarshallDestroyData(RGP_GraphPlayerData_t* data)
{
    RGP_ASSERT(data != NULL, "data should not be NULL");

    RGP_GraphFloydWarshallData_t* floydwarshallData = data->userData;
    RGP_ListDelete(floydwarshallData->dist);
    RGP_ListDelete(floydwarshallData->pred);

    RGP_GraphPlayerShutdown(data);

    free(floydwarshallData);

    RGP_GraphPlayerDestroy(data);
}

void RGP_GraphPlayerFloydWarshallInit(RGP_GraphPlayerData_t* data)
{
    RGP_GraphPoint_t* startPoint = &data->ctx->graphPoints[0];
    RGP_ASSERT(startPoint != NULL, "failed to retreive the first point");

    RGP_GraphFloydWarshallData_t* floydwarshallData = data->userData;
    static const int32_t maxDist = INT32_MAX;
    static const int32_t invalidID = RGP_GRAPH_INVALID_ID;

    RGP_GraphFloydWarshallData_t* fwData = data->userData;
    for(int32_t i = 0; i < data->ctx->pointCount; ++i)
    {
        for(int32_t j = 0; j < data->ctx->pointCount; ++j)
        {
            RGP_GraphArc_t* arc = RGP_GraphGetArcFromAToB(data->ctx, data->ctx->graphPoints[i].id, data->ctx->graphPoints[j].id);
            if(arc != NULL)
            {
                RGP_ListAddCpy(fwData->dist, &arc->valueA);
                RGP_ListAddCpy(fwData->pred, &data->ctx->graphPoints[i].id);
                RGP_GraphPlayerOverstateArc(data, arc->id);
            }
            else
            {
                RGP_ListAddCpy(fwData->dist, &maxDist);
                RGP_ListAddCpy(fwData->pred, &invalidID);
            }
        }
    }

    for(int32_t i = 0; i < data->ctx->pointCount; ++i)
    {
        fwData->dist[i * data->ctx->pointCount + i] = 0;
        fwData->pred[i * data->ctx->pointCount + i] = data->ctx->graphPoints[i].id;
    }

    RGP_LOG_TRACE("Floyd-Warshall started");
}

static void RGP_GraphPlayerFloydWarshallIterate(RGP_GraphPlayerData_t* data)
{
    RGP_GRAPH_PLAYER_DELAYED_ITERATION_START
    {
        RGP_GraphPlayerProcessWeight(data);

        RGP_GraphFloydWarshallData_t* fwData = data->userData;

        ++fwData->k;
        if(fwData->k == data->ctx->pointCount)
        {
            //process arcs state
            fwData->k = 0;
            for(int32_t i = 0; i < data->ctx->pointCount; ++i)
            {
                for(int32_t j = 0; j < data->ctx->pointCount; ++j)
                {
                    RGP_GraphArc_t* arc = RGP_GraphGetArcFromAToB(data->ctx, data->ctx->graphPoints[i].id, data->ctx->graphPoints[j].id);
                    if(arc != NULL)
                    {
                        RGP_GraphPlayerUnderstateArc(data, arc->id);
                    }
                }
            }

            for(int32_t i = 0; i < data->ctx->pointCount; ++i)
            {
                for(int32_t j = 0; j < data->ctx->pointCount; ++j)
                {
                    RGP_GraphPointID_t predID = fwData->pred[i * data->ctx->pointCount + j];
                    if(predID != RGP_GRAPH_INVALID_ID)
                    {
                        RGP_GraphArc_t* arc = RGP_GraphGetArcFromAToB(data->ctx, predID, data->ctx->graphPoints[j].id);
                        if(arc != NULL)
                        {
                            RGP_GraphPlayerOverstateArc(data, arc->id);
                        }
                    }
                }
            }
            //-------

            ++fwData->i;
            if(fwData->i == data->ctx->pointCount)
            {
                fwData->i = 0;
                ++fwData->j;
                if(fwData->j == data->ctx->pointCount)
                {
                    fwData->j = 0;
                    RGP_GraphPlayerStopFloydWarshall(data);
                    return;
                }
            }
        }

        int32_t j = fwData->j, i = fwData->i, k = fwData->k;
        int32_t distIK = fwData->dist[i * data->ctx->pointCount + k];
        int32_t distKJ = fwData->dist[k * data->ctx->pointCount + j];

        if(distIK != INT32_MAX && distKJ != INT32_MAX)
        {
            int32_t dist = distIK + distKJ;
            if(dist < fwData->dist[i * data->ctx->pointCount + j])
            {
                fwData->dist[i * data->ctx->pointCount + j] = dist;//
                fwData->pred[i * data->ctx->pointCount + j] = fwData->pred[k * data->ctx->pointCount + j];//
                RGP_GraphPlayerCurrentIt(data, data->ctx->graphPoints[k].id);
            }
        }

            // for(int32_t k = 0; k < data->ctx->pointCount; ++k)
            // {
            //     for(int32_t i = 0; i < data->ctx->pointCount; ++i)
            //     {
            //         for(int32_t j = 0; j < data->ctx->pointCount; ++j)
            //         {
            //             int32_t distIK = fwData->dist[i * data->ctx->pointCount + k];
            //             int32_t distKJ = fwData->dist[k * data->ctx->pointCount + j];
            //             if(distIK != INT32_MAX && distKJ != INT32_MAX)
            //             {
            //                 int32_t dist = distIK + distKJ;
            //                 if(dist < fwData->dist[i * data->ctx->pointCount + j])
            //                 {
            //                     fwData->dist[i * data->ctx->pointCount + j] = dist;//
            //                     fwData->pred[i * data->ctx->pointCount + j] = fwData->pred[k * data->ctx->pointCount + j];//
            //
            //                     RGP_GraphArc_t* arc = RGP_GraphGetArcFromAToB(data->ctx, fwData->pred[i * data->ctx->pointCount + j], data->ctx->graphPoints[j].id);
            //                     RGP_GraphPlayerOverstateArc(data, arc->id);
            //                 }
            //             }
            //         }
            //     }
            //
            // }

        // if(data->itCount > 3)
        // {
        //     for(int32_t i = 0; i < data->ctx->pointCount; ++i)
        //     {
        //         for(int32_t j = 0; j < data->ctx->pointCount; ++j)
        //         {
        //             RGP_GraphArc_t* arc = RGP_GraphGetArcFromAToB(data->ctx, data->ctx->graphPoints[i].id, data->ctx->graphPoints[j].id);
        //             if(arc != NULL)
        //             {
        //                 RGP_GraphPlayerUnderstateArc(data, arc->id);
        //             }
        //         }
        //     }
        //
        //     for(int32_t i = 0; i < data->ctx->pointCount; ++i)
        //     {
        //         for(int32_t j = 0; j < data->ctx->pointCount; ++j)
        //         {
        //             if(fwData->pred[i * data->ctx->pointCount + j] != RGP_GRAPH_INVALID_ID)
        //             {
        //                 if(j == i)
        //                 {
        //                     continue;
        //                 }
        //                 RGP_GraphPoint_t* point = RGP_GraphGetPointByID(data->ctx, fwData->pred[i * data->ctx->pointCount + j]);
        //                 RGP_GraphArc_t* arc = RGP_GraphGetArcFromAToB(data->ctx, point->id, data->ctx->graphPoints[j].id);
        //                 RGP_GraphPlayerOverstateArc(data, arc->id);
        //             }
        //         }
        //     }
        //     RGP_GraphPlayerStopFloydWarshall(data);
        // }

        // for(int32_t i = 0; i < data->ctx->pointCount; ++i)
        // {
        //     char predV[64] = "";
        //     for(int32_t j = 0; j < data->ctx->pointCount; ++j)
        //     {
        //         char v[64];
        //
        //         if(fwData->pred[i * data->ctx->pointCount + j] != RGP_GRAPH_INVALID_ID)
        //         {
        //             RGP_GraphPoint_t* point = RGP_GraphGetPointByID(data->ctx, fwData->pred[i * data->ctx->pointCount + j]);
        //                 RGP_StringFormat(v, 67, "%s-%s", predV, point->value);
        //         }
        //         else
        //         {
        //             RGP_StringFormat(v, 67, "%s-%d", predV, -1);
        //         }
        //         strcpy(predV, v);
        //     }
        //
        //     RGP_LOG_DEBUG("%s", predV);
        // }
        //
        // for(int32_t i = 0; i < data->ctx->pointCount; ++i)
        // {
        //     char distV[64] = "";
        //     for(int32_t j = 0; j < data->ctx->pointCount; ++j)
        //     {
        //         char d[64];
        //
        //         int32_t dist = fwData->dist[i * data->ctx->pointCount + j];
        //         if(dist == INT32_MAX)
        //         {
        //             RGP_StringFormat(d, 67, "%s-%d", distV, -1);
        //         }
        //         else
        //         {
        //             RGP_StringFormat(d, 67, "%s-%d", distV, dist);
        //         }
        //
        //         strcpy(distV, d);
        //     }
        //
        //     RGP_LOG_DEBUG("%s", distV);
        // }
    }
    RGP_GRAPH_PLAYER_DELAYED_ITERATION_END
}

void RGP_GraphPlayerFloydWarshallUpdate(RGP_GraphPlayerData_t* data)
{
    RGP_GraphPlayerSecureUpdate(data, RGP_GraphPlayerFloydWarshallIterate);
}

void RGP_GraphPlayerFloydWarshallShutdown(RGP_GraphPlayerData_t* data)
{
    if(data->defaults.onEndCallback)
    {
        data->defaults.onEndCallback(data);
    }

    RGP_GraphPlayerFloydWarshallDestroyData(data);
}
