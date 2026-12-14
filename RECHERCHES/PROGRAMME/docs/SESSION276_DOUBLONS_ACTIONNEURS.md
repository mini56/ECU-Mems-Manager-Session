# Session 276 — double raccordement des commandes d'actionneurs
Base aa8e46ac40711dcffa4ae49d68229258e6860f31. Preuve source : setupUi(this) appelle QMetaObject::connectSlotsByName(MainWindow) (génération Qt déjà contrôlée dans le run 274). Les 21 slots on_<nom du bouton>_clicked étaient également raccordés explicitement au même bouton dans le constructeur. Qt accepte des connexions identiques multiples sans UniqueConnection. Suppression des 21 raccordements redondants, conservation de l'autoconnexion, des signaux du worker et des octets de commande. Les autres connexions à des slots de noms différents restent intactes.

- m_Purge_Valve_TestButton -> Purge_Valve_Test
- m_Purge_Valve_OnButton -> Purge_Valve_On
- m_Purge_Valve_OffButton -> Purge_Valve_Off
- m_O2Heater_TestButton -> O2Heater_Test
- m_O2Heater_OnButton -> O2Heater_On
- m_O2Heater_OffButton -> O2Heater_Off
- m_Boost_Valve_TestButton -> Boost_Valve_Test
- m_Boost_Valve_OnButton -> Boost_Valve_On
- m_Boost_Valve_OffButton -> Boost_Valve_Off
- m_Fan1_TestButton -> Fan1_Test
- m_Fan2_TestButton -> Fan2_Test
- m_Fan3_TestButton -> Fan3_Test
- m_Fan1_OnButton -> Fan1_On
- m_Fan2_OnButton -> Fan2_On
- m_Fan3_OnButton -> Fan3_On
- m_Fan1_OffButton -> Fan1_Off
- m_Fan2_OffButton -> Fan2_Off
- m_Fan3_OffButton -> Fan3_Off
- m_IACMinusButton -> CloseIAC
- m_IACPlusButton -> OpenIAC
- m_AllActuatorsOffButton -> AllActuators_Off

Contrôle de régression Qt hors connexion ajouté à la fin du smoke test : déconnexion du destinataire matériel des seuls signaux testés, observation directe d'un signal par clic pour 20 boutons ; le 21e, chauffage lambda ON, est contrôlé statiquement sans déclencher son avertissement modal. Les tests existants et les protections sont conservés. Ce défaut source explique des doubles demandes possibles mais ne prouve pas que toutes les erreurs de communication observées en proviennent. Aucun nouveau firmware autorisé. Aucun test matériel effectué.
