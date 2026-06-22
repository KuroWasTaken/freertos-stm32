# freertos-stm32
# ⚙️ Architecture Logicielle Temps Réel sous FreeRTOS — STM32

> C bare-metal · FreeRTOS · STM32CubeIDE  
> Projet académique — 2026

## Description

Implémentation d'un noyau FreeRTOS en C sur microcontrôleur STM32. Le projet segmente un programme en tâches prioritaires et met en œuvre les mécanismes de synchronisation pour sécuriser les échanges de données capteurs.

## Concepts implémentés

- **Tâches FreeRTOS** : création, priorités, préemption
- **Mutex** : exclusion mutuelle sur ressources partagées
- **Queues** : échange de données inter-tâches sans blocage processeur
- **Gestion des interruptions** : ISR légères, déport en tâche

## Stack technique

- **MCU** : STM32 (Cortex-M)
- **RTOS** : FreeRTOS
- **Langage** : C bare-metal
- **IDE** : STM32CubeIDE
- **Versioning** : Git
