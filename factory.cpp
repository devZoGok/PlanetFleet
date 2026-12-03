#include "factory.h"
#include "player.h"
#include "game.h"
#include "destructable.h"
#include "gameObjectFactory.h"
#include "activeGameState.h"

#include <stateManager.h>
#include <solUtil.h>
#include <box.h>

#include <vector>

namespace battleship{
	using namespace vb01;
	using namespace std;
	using namespace gameBase;

	Factory::Factory(Player *player, int id, Vector3 pos, Quaternion rot, int buildStatus, Unit::State state) : Structure(player, id, pos, rot, buildStatus, state), rallyPoint(pos + 30 * dirVec){
		createRallyPoint();
	}

	Factory::~Factory(){
		deleteRallyPoint();
	}

	void Factory::update(){
		Structure::update();

		if(!isComplete()) return;

		if(!unitQueue.empty()) train();
	}

	//TODO replace repetetive string literals
	void Factory::initProperties(){
		Structure::initProperties();
	}

	int Factory::getNumQueueUnitsById(int unitId){
		int numUnits = 0;

		for(int qu : unitQueue)
			if(qu == unitId)
				numUnits++;

		return numUnits;
	}

	void Factory::appendToQueue(int buId){
		if(buId < buildableUnits.size() && buildableUnits[buId].buildable)
			unitQueue.push_back(buildableUnits[buId].id);
	}

	void Factory::createRallyPoint()
	{
		Box *b = new Box(Vector3(5,5,5));
		Material* rpMaterial = player->getColorMaterial();
		rpMaterial->setAllTransparent(0.25, true);
		b->setMaterial(rpMaterial);
		vb01::Vector3 pointOffset(0,15,0);
		Node *n = new Node(rallyPoint + pointOffset);
		n->attachMesh(b);
		rallyNode = n;
	}

	void Factory::deleteRallyPoint()
	{
		// This is safe even if the rallyNode has already been detached
		Root::getSingleton()->getRootNode()->dettachChild(rallyNode);
		// Cleanup to make sure deleting the mesh doesn't leave any dangling pointers for other nodes
		Mesh *mesh = rallyNode->getMesh(0);
		mesh->setMaterial(nullptr);
		delete rallyNode;
	}


	void Factory::toggleRallyPoint()
	{
		// If the rally point is displayed then toggle it to false and hide its visibility
		if(rallyPointDisplayed)
		{
			rallyPointDisplayed = false;
			Root::getSingleton()->getRootNode()->dettachChild(rallyNode);
		}
		// If the rally point is not displayed then toggle it to true and make it visible
		else
		{
			rallyPointDisplayed = true;
			Root::getSingleton()->getRootNode()->attachChild(rallyNode);
		}
	}

	void Factory::train(){
		bool training = !unitQueue.empty();
		buildStatusForeground->setVisible(training);
		buildStatusBackground->setVisible(training);

		if(training){
			ActiveGameState *activeState = (ActiveGameState*)GameManager::getSingleton()->getStateManager()->getAppStateByType(AppStateType::ACTIVE_STATE);
			Player *mainPlayer = (activeState ? activeState->getPlayer() : nullptr);

			vector<Player*> selectingPlayers = getSelectingPlayers();
			bool mainPlayerSelecting = (activeState && find(selectingPlayers.begin(), selectingPlayers.end(), mainPlayer) != selectingPlayers.end());

			destructable->displayStats(buildStatusForeground, buildStatusBackground, trainingStatus, 100, mainPlayer == player && mainPlayerSelecting, Vector2(0, -10));
			sol::table targTable = generateView()["units"][unitQueue[0] + 1];
			int costRate = (int)targTable["cost"] / 100, trainRate = (int)targTable["buildTime"] / 100;

			if(player->getResource(ResourceType::REFINEDS) >= costRate && getTime() - lastTrainTime > trainRate){
				trainingStatus++; //build status for unit being produced by factory
				player->updateResource(ResourceType::REFINEDS, -costRate, true);
				lastTrainTime = getTime();
			}

			if(trainingStatus >= 100){
				Unit *unit = GameObjectFactory::createUnit(player, unitQueue[0], pos, rot);
				player->addUnit(unit);
				unit->receiveOrder(Order(Order::TYPE::MOVE, vector<Order::Target>{Order::Target(nullptr, rallyPoint)}, Vector3::VEC_ZERO), false);

				unitQueue.erase(unitQueue.begin());
				trainingStatus = 0;

				player->incVehiclesBuilt();
			}
		}
	}

	void Factory::select()
	{
		Unit::select();

		toggleRallyPoint();
		
	}
}
