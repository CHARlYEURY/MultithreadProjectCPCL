#pragma once

#include <vector>

#include "../Common/UniformGrid.h"
#include "PhysicsTypes.h"
#include <thread>
#include <mutex>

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

	void verifAbs(const Body& _body, const Body& _otherBody, const float& _reach, int _index, int _other);

	vector<Contact>& GetContacts()
	{
		return contacts;
	}

	int GetContactCount() const
	{
		return static_cast<int>(contacts.size());
	}

private:
	const PhysicsSettings& settings;
	UniformGrid grid; // Taille de cellule = diamètre du plus gros corps : deux corps en contact sont dans des cellules voisines
	vector<Pair> pairs;
	vector<Contact> contacts;
	std::mutex pairsMutex;
};
