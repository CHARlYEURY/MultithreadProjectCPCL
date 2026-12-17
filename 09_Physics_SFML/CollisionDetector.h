#pragma once

#include <vector>

#include "../Common/UniformGrid.h"
#include "PhysicsTypes.h"
#include <thread>
#include <mutex>
#include <iostream>
#include "../Common/ThreadPool.h"

using namespace std;

/*
* La détection des collisions, en deux étapes :
*   - Broad phase  : une grille donne les paires de corps PROCHES (leurs boîtes se touchent) ;
*   - Narrow phase : pour chaque paire, le contact exact (normale, pénétration, masses, rebond).
*/
class CollisionDetector
{
public:
	explicit CollisionDetector(const PhysicsSettings& _settings);

	/* _firstMoving : les corps d'avant sont fixes (les picots) et ne cherchent pas de paires eux-mêmes */
	void BroadPhase(const vector<Body>& _bodies, const int _firstMoving);
	void NarrowPhase(const vector<Body>& _bodies, const float _subDeltaTime);
	void SetThreadCount(const int _count) { threadPool = make_unique<ThreadPool>(_count); }


	void repartBody(const vector<Body>& bodys, const int MaxBodiePerList);

	vector<Contact>& GetContacts()
	{
		return contacts;
	}

	int GetContactCount() const
	{
		return static_cast<int>(contacts.size());
	}

	ThreadPool& GetThreadPool() {
		return *threadPool;
	}

private:

	void FindPairs(const vector<Body>& bodies, const int firstMoving, const int index, vector<Pair>& out) const;

	const PhysicsSettings& settings;
	
	UniformGrid grid; // Taille de cellule = diamètre du plus gros corps : deux corps en contact sont dans des cellules voisines
	vector<Pair> pairs;
	vector<Contact> contacts;
	//std::mutex pairsMutex;

	unique_ptr<ThreadPool> threadPool;
	vector<vector<Pair>> batchPairs;

	//bool repartDone = false;
};
