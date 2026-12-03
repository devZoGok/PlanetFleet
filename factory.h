#ifndef FACTORY_H
#define FACTORY_H

#include "structure.h"

#include <vector>
#include <util.h>

namespace vb01{
	class Node;
}

namespace battleship{
	class Player;

	class Factory : public Structure{
		public:
			Factory(Player*, int, vb01::Vector3, vb01::Quaternion, int = 0, Unit::State = Unit::State::STAND_GROUND);
			~Factory();
			void update();
			void select() override;
			int getNumQueueUnitsById(int);
			void appendToQueue(int);
			void deleteRallyPoint();
			void toggleRallyPoint();
			inline void setRallyPoint(vb01::Vector3 rp){this->rallyPoint = rp;}
			inline vb01::Vector3 getRallyPoint(){return rallyPoint;}
			inline std::vector<int> getQueue(){return unitQueue;}
		private:
			std::vector<int> unitQueue;
			int maxLenQueue, trainingStatus = 0;
			vb01::s64 lastTrainTime = 0;
			vb01::Vector3 rallyPoint;
			vb01::Node* rallyNode = nullptr;
			bool rallyPointDisplayed = false;

			void initProperties();
			void train();
			void createRallyPoint();
	};
}

#endif
