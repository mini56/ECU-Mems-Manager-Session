# Audit correctif lot 9 — 29 novembre 2026
Base 17f99d942853354e93e821ae83da3fa7b6d1019f. Aucun run ni modification de Manager. 
- Réveil 1.9: ACK E9 et confirmation E9 ambigus. Refuser la seule occurrence; accepter deux occurrences. Limite assumée: refus aussi d'un câble sans écho dans ce cas non distinguable; à qualifier sur captures réelles, ne pas prétendre à une compatibilité universelle.
- MEMS2J: conversion de l'erreur de régime en complément à deux sans conversion hors plage vers int16 dépendante du compilateur. Cas limites -32768 et +32767 ajoutés.
- Test C++ de contrat: les 54 signatures publiques Manager sont désormais explicitement contrôlées dans le source. 9 vérifications ajoutées. Pas de compilation ni de validation matérielle.
- Aucun changement d'export ou d'ordinal. Reste notamment à vérifier le comportement après réponses tardives, le cycle de vie des transports directs et les profils firmware.
