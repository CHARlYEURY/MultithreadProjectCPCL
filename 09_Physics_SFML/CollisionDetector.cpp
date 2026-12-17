#include "CollisionDetector.h"

#include <algorithm>
#include <cmath>

namespace
{
	float Dot(const sf::Vector2f _a, const sf::Vector2f _b)
	{
		return _a.x * _b.x + _a.y * _b.y;
	}
}

CollisionDetector::CollisionDetector(const PhysicsSettings& _settings)
	: settings(_settings)
{	
	grid.Configure(settings.worldWidth, settings.worldHeight, 2.0f * max(settings.maxRadius, settings.pegRadius));
}

//////////// ne fonctionne pas 

//void CollisionDetector::repartBody(const vector<Body>& _bodies, const int MaxBodiePerList)
//{
//	listBodyLists.clear();
//	int count = 0; 
//	const size_t bodyCount = _bodies.size();
//
//	for (size_t i = 0; i < bodyCount; i += MaxBodiePerList)
//	{
//		listBodyLists.emplace_back();
//
//		vector<Body>& currentList = listBodyLists.back();
//
//		const size_t end = min(i + MaxBodiePerList, bodyCount);
//
//		for (size_t j = i; j < end; ++j)
//		{
//			currentList.emplace_back(_bodies[j]);
//		}
//	}
//	for (size_t k = 0; k < listBodyLists.size(); k++)
//	{
//		cout << "list numero : " << k << " : " << listBodyLists[k].size() << endl;
//	}
//	cout << listBodyLists.size() << endl;
//	repartDone = true;
//}


// ancien broadPhase, mis dans le findPair pour le passer en lambda dans 
void CollisionDetector::FindPairs(const vector<Body>& _bodies, const int _firstMoving, const int _index, vector<Pair>& _out) const
{
	const Body& _body = _bodies[_index];
	const int _cellX = grid.CellX(grid.CellOf(_index));
	const int _cellY = grid.CellY(grid.CellOf(_index));


	for (int _y = max(_cellY - 1, 0); _y <= min(_cellY + 1, grid.GetRowCount() - 1); ++_y)
	{
		for (int _x = max(_cellX - 1, 0); _x <= min(_cellX + 1, grid.GetColumnCount() - 1); ++_x)
		{
			const int _cell = grid.CellAt(_x, _y);
			for (int _slot = grid.CellBegin(_cell); _slot < grid.CellEnd(_cell); ++_slot)
			{
				const int _other = grid.ItemAt(_slot);
				if (_other >= _firstMoving && _other <= _index)
				{
					continue; // Deux corps mobiles : chaque paire une seule fois. Contre un picot : toujours
				}
				const Body& _otherBody = _bodies[_other];
				const float _reach = _body.radius + _otherBody.radius;
				if (abs(_body.position.x - _otherBody.position.x) < _reach && abs(_body.position.y - _otherBody.position.y) < _reach)
				{
					_out.push_back({ _index, _other }); // Un seul vector pour toutes les paires
					//bodyCount += 1; 

				}
			}
		}
	}
}

void CollisionDetector::BroadPhase(const vector<Body>& _bodies, const int _firstMoving)
{
	grid.Build(static_cast<int>(_bodies.size()), [&_bodies](const int index) { return _bodies[index].position; });

	const int movingCount = static_cast<int>(_bodies.size()) - _firstMoving;
	const int batchSize = 256; // taille des lots de bodies
	const int batchCount = (movingCount + batchSize - 1) / batchSize;

	batchPairs.resize(batchCount); // resize par rapport au nombre de batch 
	for (auto& value : batchPairs) value.clear(); // on clear la frame d'avant après le resize 


	threadPool->ParallelFor(movingCount, batchSize, // paralleFor a un waitIdl qui attend que tout les workers on fini
		[&](const int batch, const int begin, const int _end)
		{
			for (int i = _firstMoving + begin; i < _firstMoving + _end; ++i)
				FindPairs(_bodies, _firstMoving, i, batchPairs[batch]); // ce qu'il y avait a l'origine dans cette fonction 
		});

	pairs.clear();
	for (const auto& v : batchPairs) // on descend d'un niveau pour ajouter toute les pairs dans un seul et unique vector Pairs
		pairs.insert(pairs.end(), v.begin(), v.end());
}


void CollisionDetector::NarrowPhase(const vector<Body>& _bodies, const float _subDeltaTime)
{
	contacts.clear();
	for (const Pair& _pair : pairs)
	{
		const Body& _a = _bodies[_pair.a];
		const Body& _b = _bodies[_pair.b];
		const sf::Vector2f _delta = _b.position - _a.position;
		const float _distanceSquared = Dot(_delta, _delta);
		const float _reach = _a.radius + _b.radius;
		if (_distanceSquared >= _reach * _reach || _distanceSquared < 1e-8f)
		{
			continue; // Boîtes qui se touchent, cercles qui ne se touchent pas
		}

		//const shared_ptr<const Material> _materialA = _a.material; // On garde les matériaux vivants pendant le calcul
		//const shared_ptr<const Material> _materialB = _b.material;
		const float _restitution = max(_a.material->restitution, _b.material->restitution);

		const float _distance = sqrt(_distanceSquared);
		Contact _contact;
		_contact.a = _pair.a;
		_contact.b = _pair.b;
		_contact.normal = _delta / _distance;
		_contact.normalMass = 1.0f / (_a.inverseMass + _b.inverseMass);
		_contact._friction = sqrt(_a.material->friction * _b.material->friction);

		/* Vitesse de séparation visée : rebond si le choc est franc, sinon on corrige doucement la pénétration */
		const float _approachSpeed = -Dot(_b.velocity - _a.velocity, _contact.normal);
		const float _bounce = _approachSpeed > 30.0f ? _restitution * _approachSpeed : 0.0f;
		const float _penetration = _reach - _distance;
		const float _push = settings.positionCorrection * max(0.0f, _penetration - 0.2f) / _subDeltaTime;
		_contact.bias = max(_bounce, _push);
		contacts.push_back(_contact);
	}
}
