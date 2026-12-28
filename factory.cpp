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
		// Get the player's color material by value so that a new translucent can be created from it
		Material* rpMaterial = new Material(*player->getColorMaterial());
		rpMaterial->setAllTransparent(0.25, true);
		b->setMaterial(rpMaterial);
		vb01::Vector3 pointOffset(0,15,0);
		vb01::Vector3 pointGlbPosition = rallyPoint + pointOffset;
		// Convert to model's position
		Node *n = new Node(model->globalToLocalPosition(pointGlbPosition));
		n->attachMesh(b);
		rallyNode = n;
		rallyNode->setVisible(false);
		model->attachChild(rallyNode);
	}

	void Factory::deleteRallyPoint()
	{
		// If there is no rallyNode then return
		if(!rallyNode) return;
		model->dettachChild(rallyNode);\
		delete rallyNode;
		rallyNode = nullptr;
	}


	void Factory::toggleRallyPoint()
	{
		// If the factory is selected then set the rally node to visible
		// If the factory is not selected then set the rally node to not visible
		if(!rallyNode) return;
		else rallyNode->setVisible(selected);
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
