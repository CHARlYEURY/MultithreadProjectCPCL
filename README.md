# Projet physique multiThread 

Liam et Charly

## Lancer le projet 

lancer le .exe dans le dossier release


## Notes

#### 10/12
Voici notre progression : grâce au profileur natif de visual (choisi principalement car natif et car il permet de navigué dans le code directement sans passer par un logiciel externe) Voici les phases sur lequelle nous souhaitons effectuter une optimisation :

- BroadPhase
- solve

Plusieur test on été fait pour tenté de diviser les calcule fait durant la broadPhase, entre plusieurs thread. Néanmois la fonction étant appeler a chaque frame l'instanciation des thread nous faisait drastiquement perdre en performance. 

La solution choisi est donc de crée une nouvelle classe threadPool, nous pourrons ainsi crée plusieur pool dans plusieur class du code afin de pouvoir répartir les tâches. 

Question réfléchie (n'est pas forcément un objectif à approfondire) : Comment threader les fonction sans implementer de noueau thread en continue ? 

Peut on créer un thread à l'avance pour assigner et l'appeler plus tard ? oui avec std::move. 

Les captures des profileurs qui nous montre les point chaud de l'utilisation de l'UC

<img width="1448" height="561" alt="image" src="https://github.com/user-attachments/assets/5660b2ef-bde2-4c8c-bb6c-8ecd2092a1fd" />

<img width="1206" height="516" alt="image" src="https://github.com/user-attachments/assets/ab7fb4b1-fd90-4479-be24-a6a35261b4c2" />


#### 16/12 

Je n'ai pas réussi a optimiser en mono la broadPhase, j'ai donc commencer a chercher une optimisation multithread pour la broadPhase. 

Les calcules fait durant la broadPhase sur tout les bodies on été diviser en batch repartie entre 8 threads (value de test) Les gain sont assez grand, l'on passe d'une broadPhase de 19 ms à 4 ms. 

La charge sur le thread principale est presque diviser par deux comparer au mono. Je vais me concentrer sur l'affinage et sur l'optimisation du spawn

BroadPhase multiThread et avec optiSolver :

<img width="648" height="303" alt="image" src="https://github.com/user-attachments/assets/c4335da2-4c69-42d9-8e94-5aa68bb585d9" />



Sans multiThread et avec optiSolver :

<img width="638" height="307" alt="image" src="https://github.com/user-attachments/assets/c6ccc97c-e4e4-4008-bcd6-6556a4d8eab8" />


Opti realiser en mono sur SolveContact : 

Avancer de Vendredi -> plus de copie des material des bodies en shared_ptr, fin de foction plus légère sans la destruction des shared_ptr. 

Dimanche -> comprehension la ligne de clamp lourde à cause de l'attante de la variable _tangentSpeed qui attant la velocité.(attante en chaine)

Lundi -> allègement de la fonction clamp et dot. Mercredi -> continue to MultiThreading

Sans optiSolver :

<img width="628" height="281" alt="image" src="https://github.com/user-attachments/assets/795b1348-73b1-437f-ad15-1faf0baf9b3d" />

<img width="201" height="294" alt="image" src="https://github.com/user-attachments/assets/e28d6ff6-ea8c-4606-8532-4aad9dc70c2c" />

<img width="206" height="290" alt="image" src="https://github.com/user-attachments/assets/881ca143-6b43-4995-bae5-33262b90e10d" />

#### 17/12

Mercredi aprem -> comprehension qu'il faut utiliser le coloring pour les contact

Jeudi -> tonton claude m'explique comment je devrai créer mon coloring et son efficacité. 

Passage de mono à multi avec le threadPool et le coloring qui prepare les "couleur" avant l'appel des fonction.

<img width="623" height="281" alt="image" src="https://github.com/user-attachments/assets/151c0e76-89cd-41c0-bb2c-0ec06e24887d" />
