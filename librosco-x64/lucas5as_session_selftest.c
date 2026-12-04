/* Full physical Session205 5AS algorithm exercised with completely FAKE
 * Win32 serial and FAKE clock. No COM ports or real ECU ever opened.
 * Exactly the production lucas5as_session.c is compiled via inclusion.
 */
#include "lucas5as.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    ULONGLONG tick;
    uint8_t in[512];
    size_t in_size;
    size_t in_cursor;
    uint8_t output[64];
    size_t output_size;
    bool wake_delivered;
    bool no_wake;
    bool bad_wake;
    bool no_status;
    bool truncated_status;
    unsigned packet_size;
    bool no_echo,ambiguous;
    bool fail_write,fail_purge,failed_write_sent;
    unsigned reallocations,fail_realloc_at;
    bool fail_boundary_read;
    int opens;
    int closes;
    int breaks;
    int clear_breaks;
    int status_reads;
} fake_5as;
static fake_5as g;
static int failures;
#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr,"LUCAS5AS_SERIAL_SIM_FAIL line %d: %s\n", __LINE__,#x); \
    failures++; \
} } while(0)

static void reset_fake(void)
{
    memset(&g,0,sizeof(g));
}
static bool queue_in(const uint8_t *bytes, size_t n)
{
    if (g.in_size + n > sizeof(g.in))return false;
    memcpy(g.in + g.in_size,bytes,n);
    g.in_size += n;
    return true;
}
static void status_reply(void)
{
    uint8_t frame[255]={0};
    const size_t length=g.packet_size?g.packet_size:49u;
    uint8_t prefix[]={0x00,0x83};
    frame[0]=(uint8_t)length;
    frame[1]=0x80;
    frame[6]=0x80;
    frame[9]=0;
    frame[11]=0x80;
    frame[16]=1;frame[17]=3;frame[18]=5;frame[19]=7;
    frame[20]=0x12;frame[21]=0x34;frame[22]=0x56;
    memcpy(frame+35,"AP3.005AS-98MY",14);
    if(g.ambiguous)frame[1]=130;
    if (!g.no_echo&&!queue_in(prefix,sizeof(prefix))) failures++;
    if (!queue_in(frame,g.truncated_status ? 20 : length)) failures++;
}
static HANDLE WINAPI MockCreateFileA(LPCSTR name,DWORD access,DWORD share,
                                      LPSECURITY_ATTRIBUTES sec,DWORD creation,
                                      DWORD attributes,HANDLE other)
{
    (void)access;(void)share;(void)sec;(void)creation;(void)attributes;(void)other;
    g.opens++;
    if (!name || strcmp(name,"INVALID")==0)return INVALID_HANDLE_VALUE;
    return (HANDLE)(uintptr_t)0x5A50;
}
static BOOL WINAPI MockCloseHandle(HANDLE h)
{
    (void)h;
    g.closes++;
    return TRUE;
}
static BOOL WINAPI MockGetCommState(HANDLE h,LPDCB dcb)
{
    (void)h;
    return dcb && dcb->DCBlength==sizeof(DCB);
}
static BOOL WINAPI MockSetCommState(HANDLE h,LPDCB dcb)
{
    (void)h;
    return dcb && dcb->BaudRate==9600 && dcb->ByteSize==8 &&
           dcb->Parity==NOPARITY && dcb->StopBits==ONESTOPBIT;
}
static BOOL WINAPI MockGetCommTimeouts(HANDLE h,LPCOMMTIMEOUTS t)
{
    (void)h;
    if (!t)return FALSE;
    memset(t,0,sizeof(*t));
    return TRUE;
}
static BOOL WINAPI MockSetCommTimeouts(HANDLE h,LPCOMMTIMEOUTS t)
{
    (void)h;
    return t && t->ReadTotalTimeoutConstant==40 &&
           t->WriteTotalTimeoutConstant==500;
}
static BOOL WINAPI MockPurgeComm(HANDLE h,DWORD flags)
{
    (void)h;
    if(flags & PURGE_RXCLEAR) g.in_size=g.in_cursor=0;
    return !g.fail_purge;
}
static BOOL WINAPI MockSetCommBreak(HANDLE h)
{
    (void)h;
    g.breaks++;
    return TRUE;
}
static BOOL WINAPI MockClearCommBreak(HANDLE h)
{
    (void)h;
    g.clear_breaks++;
    return TRUE;
}
static ULONGLONG WINAPI MockGetTickCount64(void) {return g.tick;}
static VOID WINAPI MockSleep(DWORD millis) {g.tick+=(millis?millis:1);}
static BOOL WINAPI MockReadFile(HANDLE h,LPVOID dest,DWORD count,LPDWORD got,
                                LPOVERLAPPED overlap)
{
    size_t avail,n;
    (void)h;(void)overlap;
    if(!dest||!got)return FALSE;
    /* Wake arrives only after complete 2-second slow init + 300ms
     * initial delay. Bad wake and silence are tested separately. */
    if (!g.wake_delivered && !g.no_wake && g.tick>=2300 &&
        g.in_cursor==g.in_size) {
        const uint8_t wake_good[] = {0x00,0x1C,0x55,0x83,0x76};
        const uint8_t wake_bad[] = {0x00,0x1C,0x55,0x83,0xF7};
        const uint8_t *w=g.bad_wake?wake_bad:wake_good;
        g.wake_delivered=true;
        if(!queue_in(w,5))return FALSE;
    }
    avail=g.in_size-g.in_cursor;
    n=(size_t)count<avail?(size_t)count:avail;
    if(n>5)n=5; /* Fragmentation is required for this test. */
    if(n)memcpy(dest,g.in+g.in_cursor,n);
    g.in_cursor+=n;
    *got=(DWORD)n;
    if(g.fail_boundary_read&&g.in_cursor==257u&&n==1u)return FALSE;
    return TRUE;
}
static BOOL WINAPI MockWriteFile(HANDLE h,LPCVOID src,DWORD count,LPDWORD sent,
                                 LPOVERLAPPED overlap)
{
    const uint8_t* bytes=(const uint8_t*)src;
    (void)h;(void)overlap;
    if(!src||!sent||g.output_size+count>sizeof(g.output))return FALSE;
    if(g.fail_write){*sent=g.failed_write_sent?count:0;return FALSE;}
    memcpy(g.output+g.output_size,bytes,count);
    g.output_size+=count;
    *sent=count;
    if(count==1 && bytes[0]==0x83) {
        g.status_reads++;
        if(!g.no_status)status_reply();
    }
    return TRUE;
}

/* Keep Win32 call interception completely inside this fake test executable. */
#define CreateFileA MockCreateFileA
#define CloseHandle MockCloseHandle
#define GetCommState MockGetCommState
#define SetCommState MockSetCommState
#define GetCommTimeouts MockGetCommTimeouts
#define SetCommTimeouts MockSetCommTimeouts
#define PurgeComm MockPurgeComm
#define SetCommBreak MockSetCommBreak
#define ClearCommBreak MockClearCommBreak
#define GetTickCount64 MockGetTickCount64
#define Sleep MockSleep
#define ReadFile MockReadFile
#define WriteFile MockWriteFile
static size_t direct_tx,direct_rx;
static void capture_direct(int direction,const uint8_t* bytes,size_t length)
{
    CHECK(bytes&&length);
    if(direction==1)direct_tx+=length;
    else if(direction==2)direct_rx+=length;
    else CHECK(false);
}
#define MEMS_NATIVE_TRACE_FALLBACK capture_direct
static void* fake_realloc(void* ptr,size_t n)
{
    ++g.reallocations;
    return g.reallocations==g.fail_realloc_at?NULL:realloc(ptr,n);
}
#define realloc fake_realloc
#include "lucas5as_session.c"
#undef realloc
#include "lucas5as_learning.c"
#undef CreateFileA
#undef CloseHandle
#undef GetCommState
#undef SetCommState
#undef GetCommTimeouts
#undef SetCommTimeouts
#undef PurgeComm
#undef SetCommBreak
#undef ClearCommBreak
#undef GetTickCount64
#undef Sleep
#undef ReadFile
#undef WriteFile

typedef struct observed_open {uint8_t rx[512],tx[8];size_t nr,nt;} observed_open;
static void capture_open(void* user,int direction,uint64_t tick,const uint8_t* bytes,size_t length)
{
    observed_open* p=(observed_open*)user;
    CHECK(tick==g.tick&&length>0);
    if(direction==1){CHECK(length<=sizeof(p->tx)-p->nt);if(length<=sizeof(p->tx)-p->nt){memcpy(p->tx+p->nt,bytes,length);p->nt+=length;}}
    else if(direction==2){CHECK(length<=sizeof(p->rx)-p->nr);if(length<=sizeof(p->rx)-p->nr){memcpy(p->rx+p->nr,bytes,length);p->nr+=length;}}
    else CHECK(false);
}
int main(void)
{
    mems_manager_lucas5as_session *session=NULL;
    uint8_t packet[255]={0};
    size_t got=0;
    mems_manager_lucas5as_status status;

    reset_fake();
    CHECK(mems_manager_lucas5as_open_normal("COM99",&session));
    CHECK(session!=NULL);
    CHECK(g.opens==1 && g.closes==0);
    CHECK(g.tick>=2300 && g.breaks>0 && g.clear_breaks>0);
    CHECK(g.status_reads==1 && g.output[0]==0x83);
    CHECK(direct_tx==1&&direct_rx>=49);
    CHECK(mems_manager_lucas5as_initial_status(session,packet,sizeof(packet),&got));
    CHECK(got==49 && packet[0]==49 && packet[1]==0x80);
    CHECK(mems_manager_lucas5as_decode_status(packet,got,&status));
    CHECK(status.description_length==14);
    CHECK(!mems_manager_lucas5as_initial_status(session,packet,30,&got));

    /* Request a second live read through the SAME fake COM session. */
    g.in_size=g.in_cursor=0;
    const size_t prior_rx=direct_rx;
    CHECK(mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got));
    CHECK(direct_tx==2&&direct_rx>prior_rx);
    CHECK(got==49 && g.status_reads==2);
    CHECK(g.output_size==2 && g.output[1]==0x83);

    {
        uint8_t wire[257];size_t n=0;bool valid=false;
        for(unsigned echo=0;echo<2;++echo)for(unsigned length=128;length<=255;++length){
            g.no_echo=echo==0;g.packet_size=length;g.output_size=0;
            const bool unique=!(echo&&length==130u);
            const bool ok=mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got);
            CHECK(ok==unique);
            CHECK(mems_manager_lucas5as_last_wire_status(session,NULL,0,&n,&valid)&&valid==unique&&n==length+(echo?2u:0u));
            CHECK(mems_manager_lucas5as_last_wire_status(session,wire,sizeof(wire),&n,&valid)&&wire[echo?2:0]==length);
            if(ok)CHECK(got==length&&!memcmp(wire+(echo?2:0),packet,length));
        }
        g.no_echo=true;g.packet_size=131;g.ambiguous=true;g.output_size=0;
        CHECK(!mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got));
        CHECK(mems_manager_lucas5as_last_wire_status(session,wire,sizeof(wire),&n,&valid)&&n==131&&!valid&&wire[0]==131&&wire[1]==130);
        g.ambiguous=false;g.packet_size=255;g.output_size=0;
        CHECK(!mems_manager_lucas5as_read_status(session,packet,127,&got));
        CHECK(mems_manager_lucas5as_last_wire_status(session,wire,sizeof(wire),&n,&valid)&&n==255&&valid);
        g.no_echo=false;g.packet_size=0;g.output_size=0;
    }
    g.no_status=true;
    got=867;
    CHECK(!mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got));
    CHECK(got==867); /* no false success on timeout */
    g.no_status=false;
    g.truncated_status=true;
    CHECK(!mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got));
    CHECK(got==867);
    {size_t n=0;bool valid=true;uint8_t wire[22];
     CHECK(mems_manager_lucas5as_last_wire_status(session,wire,sizeof(wire),&n,&valid)&&n==22&&!valid);}
    g.fail_write=true;
    CHECK(!mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got));
    CHECK(mems_manager_lucas5as_initial_status(session,packet,sizeof(packet),&got)&&got==49&&packet[0]==49&&packet[1]==0x80);
    g.fail_write=false;
    CHECK(!mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got));
    mems_manager_lucas5as_close(session);
    session=NULL;
    CHECK(g.closes==1);

    reset_fake();
    CHECK(mems_manager_lucas5as_open_normal("COM99",&session));
    {
        uint8_t saved[255],actual[255];size_t n=0,m=0;bool valid=false;
        CHECK(mems_manager_lucas5as_last_wire_status(session,saved,sizeof(saved),&n,&valid)&&valid&&n==51);
        const int before=g.status_reads;
        g.fail_purge=true;
        CHECK(!mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got)&&g.status_reads==before);
        CHECK(mems_manager_lucas5as_last_wire_status(session,actual,sizeof(actual),&m,&valid)&&valid&&m==n&&!memcmp(saved,actual,n));
    }
    mems_manager_lucas5as_close(session);session=NULL;

    for(unsigned sent=0;sent<2u;++sent){
        reset_fake();
        CHECK(mems_manager_lucas5as_open_normal("COM99",&session));
        uint8_t saved[255],actual[255];size_t n=0,m=999;bool valid=false;
        CHECK(mems_manager_lucas5as_last_wire_status(session,saved,sizeof(saved),&n,&valid)&&valid&&n==51);
        g.fail_write=true;g.failed_write_sent=sent!=0;
        got=999;memset(packet,0xCD,sizeof(packet));
        CHECK(!mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got)&&got==999&&packet[0]==0xCD);
        CHECK(mems_manager_lucas5as_last_wire_status(session,actual,sizeof(actual),&m,&valid));
        if(sent)CHECK(m==0&&!valid);
        else CHECK(valid&&m==n&&!memcmp(saved,actual,n));
        mems_manager_lucas5as_close(session);session=NULL;
    }

    reset_fake();
    g.bad_wake=true;
    CHECK(!mems_manager_lucas5as_open_normal("COM99",&session));
    CHECK(session==NULL && g.opens==1 && g.closes==1);
    CHECK(g.status_reads==0); /* no 83 to wrong 55 83 F7 */

    reset_fake();
    g.no_wake=true;
    CHECK(!mems_manager_lucas5as_open_normal("COM99",&session));
    CHECK(session==NULL && g.status_reads==0 && g.closes==1);

    reset_fake();
    g.no_status=true;
    CHECK(!mems_manager_lucas5as_open_normal("COM99",&session));
    CHECK(session==NULL && g.status_reads==1 && g.closes==1);

    reset_fake();
    g.fail_write=true;
    CHECK(!mems_manager_lucas5as_open_normal("COM99",&session));
    CHECK(session==NULL && g.closes==1);

    reset_fake();
    CHECK(!mems_manager_lucas5as_open_normal("INVALID",&session));
    CHECK(session==NULL && g.opens==1);
    CHECK(!mems_manager_lucas5as_open_normal(NULL,&session));
    CHECK(!mems_manager_lucas5as_open_normal("COM99",NULL));

    {
        observed_open evidence={0};
        reset_fake();g.bad_wake=true;
        CHECK(!mems_manager_lucas5as_open_normal_observed("COM99",&session,capture_open,&evidence));
        CHECK(session==NULL&&g.closes==1&&evidence.nt==0&&evidence.nr==5&&evidence.rx[4]==0xF7);
        memset(&evidence,0,sizeof(evidence));reset_fake();g.truncated_status=true;
        CHECK(!mems_manager_lucas5as_open_normal_observed("COM99",&session,capture_open,&evidence));
        CHECK(session==NULL&&g.closes==1&&evidence.nt==1&&evidence.tx[0]==0x83&&evidence.nr==27);
        CHECK(evidence.rx[2]==0x55&&evidence.rx[4]==0x76);
        memset(&evidence,0,sizeof(evidence));reset_fake();
        CHECK(mems_manager_lucas5as_open_normal_observed("COM99",&session,capture_open,&evidence));
        CHECK(evidence.nt==1&&evidence.nr==56);
        CHECK(mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got));
        CHECK(evidence.nt==1&&evidence.nr==56);
        mems_manager_lucas5as_close(session);session=NULL;
    }

    /* A second allocation failure cannot prevent a fragmented response
     * from fitting in the already allocated buffer, even exactly full.
     * A 257th byte needs growth but remains evidence if growth fails. */
    for(unsigned echo=0;echo<2u;++echo){
        static const unsigned sizes[]={49,128,200,253,254,255};
        reset_fake();g.fail_realloc_at=2;
        CHECK(mems_manager_lucas5as_open_normal("COM99",&session));
        if(!session)continue;
        CHECK(g.reallocations==1u&&session->last_wire_capacity==256u);
        for(size_t j=0;j<sizeof(sizes)/sizeof(sizes[0]);++j){
            if(echo&&sizes[j]==255u)continue;
            g.packet_size=sizes[j];g.no_echo=echo==0;
            uint8_t wire[257];size_t n=0;bool valid=false;got=999;
            CHECK(mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got));
            CHECK(got==sizes[j]&&g.reallocations==1u);
            CHECK(mems_manager_lucas5as_last_wire_status(session,wire,sizeof(wire),&n,&valid));
            CHECK(valid&&n==sizes[j]+(echo?2u:0u)&&!memcmp(packet,wire+(echo?2u:0u),sizes[j]));
        }
        g.no_echo=false;g.packet_size=255;got=999;memset(packet,0xCD,sizeof(packet));
        CHECK(!mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got));
        CHECK(g.reallocations==2u&&got==999&&packet[0]==0xCD&&!session->connected);
        uint8_t wire[257];size_t n=0;bool valid=true;
        CHECK(mems_manager_lucas5as_last_wire_status(session,wire,sizeof(wire),&n,&valid));
        CHECK(n==257u&&!valid&&wire[0]==0&&wire[1]==0x83&&wire[2]==255u&&wire[256]==0);
        n=999;valid=true;
        CHECK(!mems_manager_lucas5as_last_wire_status(session,wire,256u,&n,&valid)&&n==999&&valid);
        CHECK(mems_manager_lucas5as_last_wire_status(session,NULL,0,&n,&valid)&&n==257u&&!valid);
        mems_manager_lucas5as_close(session);session=NULL;
    }
    /* The inline byte is also retained when the driver reports an
     * error together with the byte. No allocation or success promotion. */
    reset_fake();
    CHECK(mems_manager_lucas5as_open_normal("COM99",&session));
    if(session){
        g.packet_size=255;g.fail_boundary_read=true;got=999;
        memset(packet,0xCD,sizeof(packet));
        CHECK(!mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got));
        CHECK(g.reallocations==1u&&got==999&&packet[0]==0xCD&&!session->connected);
        uint8_t wire[257];size_t n=0;bool valid=true;
        CHECK(mems_manager_lucas5as_last_wire_status(session,wire,sizeof(wire),&n,&valid)&&n==257u&&!valid&&wire[256]==0);
        mems_manager_lucas5as_close(session);session=NULL;
    }
    reset_fake();g.packet_size=255;
    CHECK(mems_manager_lucas5as_open_normal("COM99",&session));
    if(session){
        uint8_t wire[257];size_t n=0;bool valid=false;
        CHECK(g.reallocations==2u&&session->last_wire_capacity>=257u);
        CHECK(mems_manager_lucas5as_initial_status(session,packet,sizeof(packet),&got)&&got==255u);
        CHECK(mems_manager_lucas5as_last_wire_status(session,wire,sizeof(wire),&n,&valid)&&n==257u&&valid);
        mems_manager_lucas5as_close(session);session=NULL;
    }

    /* Learning is a host transmission state, not an ECU acknowledgement. */
    reset_fake();
    CHECK(mems_manager_lucas5as_open_normal("COM99",&session));
    CHECK(mems_manager_lucas5as_start_fob_learning(session));
    CHECK(!mems_manager_lucas5as_read_status(session,packet,sizeof(packet),&got));
    CHECK(!mems_manager_lucas5as_start_fob_learning(session));
    g.fail_write=true;
    CHECK(!mems_manager_lucas5as_stop_fob_learning(session));
    g.fail_write=false;
    mems_manager_lucas5as_close(session);session=NULL;
    CHECK(g.output_size==3&&g.output[1]==0x5F&&g.output[2]==0x6F&&g.closes==1);
    if(failures){
        fprintf(stderr,"LUCAS5AS_SESSION_SELFTEST_FAIL %d\n",failures);
        return 1;
    }
    puts("LUCAS5AS_SESSION_SELFTEST_PASS: fake Win32 5baud/9600 handshake, real status reader, timeout/invalids");
    return 0;
}
