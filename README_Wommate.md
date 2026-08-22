# Wommate 🦯

Prototype de canne intelligente pour personnes non-voyantes, développé sur Arduino.

## Présentation

Wommate est un dispositif embarqué conçu pour être fixé sur une canne blanche classique. Il combine trois fonctions de sécurité en un seul système low-cost et facilement reproductible :

- **Détection d'obstacles** par capteur ultrason, avec alerte sonore dont la fréquence s'adapte à la distance de l'obstacle.
- **Détection de chute** par centrale inertielle (accéléromètre + gyroscope), via un algorithme en deux phases qui limite les faux positifs.
- **Alerte d'urgence** par SMS automatique vers un contact désigné, en cas de chute confirmée.

## Matériel utilisé

| Composant | Fonction |
|---|---|
| Arduino Uno | Microcontrôleur |
| HC-SR04 | Capteur ultrason – détection d'obstacles |
| Buzzer | Alerte sonore |
| MPU-6050 | Accéléromètre / gyroscope – détection de chute |
| SIM908 | Module GSM – envoi de SMS d'urgence |

## Fonctionnement

### Détection d'obstacles
Le capteur HC-SR04 mesure en continu la distance jusqu'à l'obstacle le plus proche. Le buzzer émet une alerte dont le délai entre deux signaux diminue à mesure que l'obstacle se rapproche (de 600 ms à 50 ms entre 100 cm et 5 cm).

### Détection de chute
L'algorithme repose sur une détection en deux étapes, pensée pour éviter les fausses alertes :

1. **Chute libre** : une magnitude d'accélération anormalement faible est détectée (le dispositif est en train de tomber).
2. **Impact** : si un pic d'accélération important survient dans la seconde qui suit, la chute est confirmée.

Seule la combinaison des deux déclenche l'alerte — un choc brusque seul, ou une phase d'apesanteur seule, ne suffit pas.

### Alerte SMS
En cas de chute confirmée, le module SIM908 envoie un SMS d'urgence via commandes AT. Cette fonction est isolée du reste du code : le shield SIM908 partage le port série matériel (D0/D1) avec la liaison de débogage USB, donc les deux ne peuvent pas être utilisés simultanément. L'envoi de SMS n'est donc déclenché que lors d'une détection réelle, jamais en continu.

## État du projet

Prototype fonctionnel : détection d'obstacles et détection de chute testées et opérationnelles. L'envoi de SMS est implémenté et prêt ; la validation en conditions réseau réelles est en cours.

**Pistes d'amélioration envisagées :** calibration des seuils de détection sur davantage de données réelles, intégration mécanique dans une canne, tests utilisateurs.

## Branchement

```
HC-SR04   Trig -> D7   | Echo -> D12
Buzzer          -> D11
MPU-6050 (I2C)  : SDA -> A4  | SCL -> A5
SIM908          : VIN, GND, D3, D4, D5, RX -> TX(D1), TX -> RX(D0)
                  (débrancher RX/TX à chaque upload de code)
```

## Auteure

Fatou Fall — Élève-ingénieure en Informatique & Télécommunications, Institut Polytechnique de Saint-Louis, Université Gaston Berger (Sénégal).
