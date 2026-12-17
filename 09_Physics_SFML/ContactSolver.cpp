#include "ContactSolver.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <bit>

namespace
{
	float Dot(const sf::Vector2f _a, const sf::Vector2f _b)
	{
		return _a.x * _b.x + _a.y * _b.y;
	}
}

void ContactSolver::Solve(vector<Contact>& _contacts, vector<Body>& _bodies, 
	const int _iterations, ThreadPool& _threadPoolRef, int firstMoving)
{
	
	Coloring(_contacts, _bodies.size(), firstMoving);

	for (int _iteration = 0; _iteration < _iterations; ++_iteration)
	{
		for (vector<int>& _colors : _indexColor) {

			const int _count = static_cast<int>(_colors.size());
			if (_count == 0) continue;

			_threadPoolRef.ParallelFor((int)_colors.size(), batchSize, [&](const int _batch, const int _begin, const int _end)
				{
					for (size_t _index = _begin; _index < _end; _index++)
					{
						SolveContact(_contacts[_colors[_index]], _bodies);

					}
				});
		}
	}

	//for (int _iteration = 0; _iteration < _iterations; ++_iteration)
	//{
	//	for (Contact& _contact : _contacts)
	//	{
	//		SolveContact(_contact, _bodies);
	//	}
	//}
}

void ContactSolver::Coloring(vector<Contact>& _contact, size_t bodyCount, int _firstMoving)
{
	for (vector<int>& colors : _indexColor) {
		colors.clear();
	}
	bodyMask.assign(bodyCount, 0);

	for (size_t _index = 0; _index < (int)_contact.size(); _index++)
	{
		const Contact& newContact = _contact[_index];
		uint64_t actual = 0;
		if (newContact.a >= _firstMoving) actual |= bodyMask[newContact.a];
		if (newContact.b >= _firstMoving) actual |= bodyMask[newContact.b];

		const int color = countr_zero(~actual);   // <bit>, première couleur libre
		if (color >= _indexColor.size()) _indexColor.resize(color + 1);
		_indexColor[color].push_back(_index);

		const uint64_t bit = 1ull << color;   // un seul bit allumé, à la position color
		if (newContact.a >= _firstMoving) bodyMask[newContact.a] |= bit;
		if (newContact.b >= _firstMoving) bodyMask[newContact.b] |= bit;
	}
}

void ContactSolver::SolveContact(Contact& _contact, vector<Body>& _bodies) const
{
	Body& _a = _bodies[_contact.a];
	Body& _b = _bodies[_contact.b];

	/* Impulsion normale : cumulée et jamais négative (un contact pousse, il ne tire pas) */
	const float _normalSpeed = Dot(_b.velocity - _a.velocity, _contact.normal);
	const sf::Vector2f _tangent(-_contact.normal.y, _contact.normal.x);
	const float _tangentSpeed = Dot(_b.velocity - _a.velocity, _tangent);
	const float _oldNormal = _contact.normalImpulse;
	_contact.normalImpulse = max(0.0f, _oldNormal + _contact.normalMass * (_contact.bias - _normalSpeed));
	const sf::Vector2f _normalImpulse = _contact.normal * (_contact.normalImpulse - _oldNormal);
	_a.velocity -= _normalImpulse * _a.inverseMass;
	_b.velocity += _normalImpulse * _b.inverseMass;

	/* Frottement : limité par l'impulsion normale (loi de Coulomb), coefficient moyen des deux matériaux */
	//const float _friction = sqrt(_a.material->friction * _b.material->friction); deplacement du calcul dans la narrowPhase au lieu d'etre fais 40x
	// Dot est celui qui fais que la ligne clamp est lourde

	const float _maxFriction = _contact._friction * _contact.normalImpulse;
	const float _oldTangent = _contact.tangentImpulse;
	_contact.tangentImpulse = clamp(_oldTangent - _contact.normalMass * _tangentSpeed, -_maxFriction, _maxFriction); 
	const sf::Vector2f _tangentImpulse = _tangent * (_contact.tangentImpulse - _oldTangent);
	_a.velocity -= _tangentImpulse * _a.inverseMass;
	_b.velocity += _tangentImpulse * _b.inverseMass;

	//cout << this_thread::get_id() << "je travaille" << endl;
} 
// destruction des shared_ptr extremement lourd

// mettre des point d'arret pour verifier les valeurs car certain = 0 pour rien.


//void ContactSolver::SolveContact(Contact& _contact, vector<Body>& _bodies) const
//{
//	Body& _a = _bodies[_contact.a];
//	Body& _b = _bodies[_contact.b];
//	const shared_ptr<const Material> _materialA = _a.material; // On garde les matériaux vivants pendant le calcul
//	const shared_ptr<const Material> _materialB = _b.material;
//
//	/* Impulsion normale : cumulée et jamais négative (un contact pousse, il ne tire pas) */
//	const float _normalSpeed = Dot(_b.velocity - _a.velocity, _contact.normal);
//	const float _oldNormal = _contact.normalImpulse;
//	_contact.normalImpulse = max(0.0f, _oldNormal + _contact.normalMass * (_contact.bias - _normalSpeed));
//	const sf::Vector2f _normalImpulse = _contact.normal * (_contact.normalImpulse - _oldNormal);
//	_a.velocity -= _normalImpulse * _a.inverseMass; // On écrit dans a ET dans b
//	_b.velocity += _normalImpulse * _b.inverseMass;
//
//	/* Frottement : limité par l'impulsion normale (loi de Coulomb), coefficient moyen des deux matériaux */
//	const float _friction = sqrt(_materialA->friction * _materialB->friction);
//	const sf::Vector2f _tangent(-_contact.normal.y, _contact.normal.x);
//	const float _tangentSpeed = Dot(_b.velocity - _a.velocity, _tangent);
//	const float _maxFriction = _friction * _contact.normalImpulse;
//	const float _oldTangent = _contact.tangentImpulse;
//	_contact.tangentImpulse = clamp(_oldTangent - _contact.normalMass * _tangentSpeed, -_maxFriction, _maxFriction);
//	const sf::Vector2f _tangentImpulse = _tangent * (_contact.tangentImpulse - _oldTangent);
//	_a.velocity -= _tangentImpulse * _a.inverseMass;
//	_b.velocity += _tangentImpulse * _b.inverseMass;
//}