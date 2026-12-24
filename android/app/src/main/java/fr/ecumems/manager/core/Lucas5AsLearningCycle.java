package fr.ecumems.manager.core;

import java.io.IOException;

/** Explicit service learning state, mirrors PC: USB transmission is not ECU acceptance. */
final class Lucas5AsLearningCycle {
    enum Phase { IDLE, START_SENT, UNCERTAIN }
    interface Transmit {void send(int command)throws IOException;}
    private Phase phase=Phase.IDLE;
    Phase phase(){return phase;}
    boolean possiblyActive(){return phase!=Phase.IDLE;}
    boolean begin(Transmit transmit){
        if(possiblyActive())return false;
        phase=Phase.UNCERTAIN;
        try{transmit.send(0x5f);phase=Phase.START_SENT;return true;}catch(IOException e){return false;}
    }
    boolean finish(Transmit transmit){
        if(!possiblyActive())return false;
        try{transmit.send(0x6f);phase=Phase.IDLE;return true;}catch(IOException e){phase=Phase.UNCERTAIN;return false;}
    }
}
