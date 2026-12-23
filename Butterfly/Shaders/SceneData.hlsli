#pragma once

#include "Common.hlsli"
#include "Mesh.hlsli"
#include "Material.hlsli"
#include "Model.hlsli"
#include "Light.hlsli"
#include "ReflectionProbe.hlsli"

struct SceneData
{
    int MeshBuffer;
    int NumMeshes;

    int ModelBuffer;
    int NumModels;

    int LightBuffer;
    int NumLights;

    int MaterialBuffer;
    int NumMaterials;

    int ReflectionProbeBuffer;
    int NumReflectionProbes;
    
    int GetNumMeshes() { return NumMeshes; }
    int GetNumModels() { return NumModels; }
    int GetNumLights() { return NumLights; }
    int GetNumMaterials() { return NumMaterials; }
    int GetNumReflectionProbes() { return NumReflectionProbes; }

    Mesh GetMesh(int index)
    {
        StructuredBuffer<Mesh> meshBuffer = ResourceDescriptorHeap[MeshBuffer];
        return meshBuffer[index];
    }

    ModelData GetModelData(int index)
    {
        StructuredBuffer<ModelData> modelDataBuffer = ResourceDescriptorHeap[ModelBuffer];
        return modelDataBuffer[index];
    }

    Light GetLight(int index)
    {
        StructuredBuffer<Light> lightBuffer = ResourceDescriptorHeap[LightBuffer];
        return lightBuffer[index];
    }

    MaterialData GetMaterial(int index)
    {
        StructuredBuffer<MaterialData> materialBuffer = ResourceDescriptorHeap[MaterialBuffer];
        return materialBuffer[index];
    }

    ReflectionProbe GetReflectionProbe(int index)
    {
        StructuredBuffer<ReflectionProbe> reflectionProbeBuffer = ResourceDescriptorHeap[ReflectionProbeBuffer];
        return reflectionProbeBuffer[index];
    }

    StructuredBuffer<ReflectionProbe> GetReflectionProbeBuffer()
    {
        StructuredBuffer<ReflectionProbe> reflectionProbeBuffer = ResourceDescriptorHeap[ReflectionProbeBuffer];
        return reflectionProbeBuffer;
    }
};

SceneData GetSceneData(uint sceneDataIndex)
{
    ConstantBuffer<SceneData> sceneData = ResourceDescriptorHeap[sceneDataIndex];
    return sceneData;
}
