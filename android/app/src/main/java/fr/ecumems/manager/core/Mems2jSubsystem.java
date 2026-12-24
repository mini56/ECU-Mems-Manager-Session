package fr.ecumems.manager.core;
/** DDBR2907 manual dispatcher, exact catalog order. These indices are UI choices,
 * not wire commands. Direct cards and guided K/warm paths are kept distinct. */
public final class Mems2jSubsystem {
    private Mems2jSubsystem(){}
    public static final String[] LABELS={"Injecteurs — DDBR4101","Commutateur de climatisation — DDBR5702","Papillon — DDBR5704",
        "MAP — DDBR5101","Ralenti et pas à pas — DDBR5201","Sonde(s) lambda — DDBR5405","Contact d’allumage — DDBR4702",
        "Bobines — DDBR5913","Vilebrequin — DDBR5305","Arbre à cames — DDBR5300","ECM — DDBR4406","Butée papillon — DDBR5203"};
    public static int kIndex(int menu){switch(menu){case 0:return 0;case 1:return 1;case 2:return 2;case 6:return 3;case 7:return 4;default:return -1;}}
    // -2 = ask MAP mileage only; 3 = B2; 4 = B5; -1 = not a warm path.
    public static int warmIndex(int menu){return menu==3?-2:menu==4?3:menu==11?4:-1;}
    public static Mems2jWorkshop.Action direct(int menu){
        switch(menu){case 5:return Mems2jWorkshop.Action.LAMBDA;case 8:return Mems2jWorkshop.Action.CRANK;
            case 9:return Mems2jWorkshop.Action.CAM_CHECK;case 10:return Mems2jWorkshop.Action.SELF_TEST_READ;default:return null;}
    }
}
