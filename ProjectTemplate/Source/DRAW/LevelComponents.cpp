#include "DrawComponents.h"
#include "../GAME/GameComponents.h"
#include "../CCL.h"

namespace DRAW {

	void Construct_CPULevel(entt::registry& registry, entt::entity entity) {
		auto& cpuLevel = registry.get<CPULevel>(entity);
		const char* LevelPath = cpuLevel.levelFile.c_str();
		const char* h2bFolderPath = cpuLevel.modelFolder.c_str();
		GW::SYSTEM::GLog log;
		log.Create("levelLog");
		log.EnableConsoleLogging(true);
		cpuLevel.levelData.LoadLevel(LevelPath, h2bFolderPath, log);
		
	}

	void Construct_GPULevel(entt::registry& registry, entt::entity entity) {
		const auto& cpuLevel = registry.try_get<CPULevel>(entity);
	
		registry.emplace<VulkanIndexBuffer>(entity);
		registry.emplace<std::vector<unsigned int>>(entity, cpuLevel->levelData.levelIndices);
		registry.patch<VulkanIndexBuffer>(entity);

		registry.emplace<VulkanVertexBuffer>(entity);
		registry.emplace<std::vector<H2B::VERTEX>>(entity, cpuLevel->levelData.levelVertices);
		registry.patch<VulkanVertexBuffer>(entity);

		ModelManager& Models = registry.ctx().get<ModelManager>();
		
		
		//for each object
		for (auto entity : cpuLevel->levelData.blenderObjects) {
			//Create a mesh collections variable
			MeshCollections MeshCollection;
			//Get the model that I am going to effect
			auto model = cpuLevel->levelData.levelModels[entity.modelIndex];
			//For each mesh in the model,
			for (int i = 0; i < model.meshCount; i++) {
				//I am getting the specific mesh,
				auto mesh = cpuLevel->levelData.levelMeshes[model.meshStart + i];
				//Creating a new entity to effect and giving it Geometry and a GPU instance from the mesh.
				entt::entity newEntity = registry.create();
				registry.emplace<GeometryData>(newEntity, model.indexStart + mesh.drawInfo.indexOffset, mesh.drawInfo.indexCount, model.vertexStart);
				registry.emplace<GPUInstance>(newEntity, cpuLevel->levelData.levelTransforms[entity.transformIndex], cpuLevel->levelData.levelMaterials[model.materialStart + i].attrib);
				auto thisCollider = cpuLevel->levelData.levelColliders[model.colliderIndex];
				MeshCollection.collider = thisCollider;
				MeshCollection.modelName = std::string(entity.blendername);
				
				//Getting the isCollidable from the blender objects
				//if the model is collidable, make a new entity to handle the collisons
				if (model.isCollidable) {
					entt::entity collidableEntity = registry.create();
					registry.emplace<GAME::isCollidable>(collidableEntity);
					registry.emplace<MeshCollections>(collidableEntity, MeshCollection);
					registry.emplace<GAME::obstacle>(collidableEntity);
					registry.emplace<GAME::Transform>(collidableEntity, cpuLevel->levelData.levelTransforms[entity.transformIndex]);
				}

				if (model.gameType) {
					registry.emplace<DoNotRender>(newEntity);
				}
				MeshCollection.entities.push_back(newEntity);
			}
			Models.MeshMap.emplace(MeshCollection.modelName, MeshCollection);
		}


	}
	void DestroyMeshCollection(entt::registry& registry, entt::entity entity) {
		for (auto& mesh : registry.get<MeshCollections>(entity).entities) {
			registry.destroy(mesh);
		}
	}

	CONNECT_COMPONENT_LOGIC() {
		// register the Window component's logic
		registry.on_construct<CPULevel>().connect<Construct_CPULevel>();
		registry.on_construct<GPULevel>().connect<Construct_GPULevel>();
		registry.on_destroy <MeshCollections>().connect<DestroyMeshCollection>();
	}
}