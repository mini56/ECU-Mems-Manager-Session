static quint8 byteAt(const QByteArray &bytes, int index)
{
    return static_cast<quint8>(static_cast<unsigned char>(bytes.at(index)));
}

static bool exactModeReply(const QByteArray &response, quint8 modeValue)
{
    if (response.size() == 2)
        return byteAt(response, 0) == 0xF0 && byteAt(response, 1) == modeValue;
    if (response.size() == 3)
        return byteAt(response, 0) == 0xF0 && byteAt(response, 1) == 0xF0 &&
               byteAt(response, 2) == modeValue;
    return false;
}

static bool decodeKnownModeReply(const QByteArray &response, quint8 *modeValue)
{
    if (!modeValue)
        return false;
    const quint8 modes[] = {0x14, 0x1E, 0x50};
    for (quint8 mode : modes)
    {
        if (exactModeReply(response, mode))
        {
            *modeValue = mode;
            return true;
        }
    }
    return false;
}

static bool exactEchoReply(const QByteArray &response, quint8 value)
{
    if (response.size() == 1)
        return byteAt(response, 0) == value;
    if (response.size() == 2)
        return byteAt(response, 0) == value && byteAt(response, 1) == value;
    return false;
}

struct MappedSerialContext {
    mems_info *info;
    bool localEcho;
    bool timingsOk;
    bool benchTrace;
    bool echoKnown;
    MappedSerialContext(mems_info *port,bool echo,bool trace,bool known):info(port),localEcho(echo),timingsOk(true),benchTrace(trace),echoKnown(known){}
};
static bool parseExactWordReply(const QByteArray &response, quint8 command, bool localEcho, quint16 *value)
{
    return MemsMode4Reply::decode(reinterpret_cast<const std::uint8_t*>(response.constData()),
        static_cast<std::size_t>(response.size()),command,localEcho,value);
}

static quint16 highWordC001(quint16 value)
{
    const quint32 product = quint32(value) * quint32(0xC001u);
    return quint16((product >> 16) & 0xFFFFu);
}

static bool exchangeByte(MappedSerialContext &transport, quint8 command, QByteArray &response,
                         int quietLimitMs = 30)
{
    response.clear();
    auto *info=transport.info;
    if (!transport.timingsOk || !info || !mems_is_connected(info))
        return false;

#ifdef WIN32
    HANDLE h = info->sd;
    if (h == INVALID_HANDLE_VALUE || h == NULL)
        return false;

    COMMTIMEOUTS oldTimeouts;
    if (!GetCommTimeouts(h, &oldTimeouts))
        return false;

    COMMTIMEOUTS timeouts = oldTimeouts;
    const bool fast = quietLimitMs <= 20;
    timeouts.ReadIntervalTimeout = fast ? 5 : 20;
    timeouts.ReadTotalTimeoutConstant = fast ? 10 : 35;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 100;
    timeouts.WriteTotalTimeoutMultiplier = 5;
    if (!SetCommTimeouts(h, &timeouts))
        return false;
    const auto restoreTimings=[&](){
        if (!SetCommTimeouts(h, &oldTimeouts)) {
            transport.timingsOk=false;
            return false;
        }
        return true;
    };

    if (!PurgeComm(h, PURGE_RXCLEAR))
    {
        restoreTimings();
        return false;
    }

    const unsigned char tx = command;
    DWORD written = 0;
    if (!(transport.benchTrace ? ecu_trace_write_file(h,&tx,1,&written,NULL) : WriteFile(h,&tx,1,&written,NULL)) || written != 1)
    {
        restoreTimings();
        return false;
    }

    QElapsedTimer overall;
    QElapsedTimer quiet;
    overall.start();
    quiet.start();
    bool gotAny = false;
    while (overall.elapsed() < 900 && (!gotAny || quiet.elapsed() < quietLimitMs))
    {
        unsigned char buffer[64];
        DWORD count = 0;
        if (!(transport.benchTrace ? ecu_trace_read_file(h,buffer,sizeof(buffer),&count,NULL) : ReadFile(h,buffer,sizeof(buffer),&count,NULL)))
            break;
        if (count > 0)
        {
            response.append(reinterpret_cast<const char*>(buffer), int(count));
            gotAny = true;
            quiet.restart();
        }
    }

    return restoreTimings() && gotAny;
#else
    const int fd = info->sd;
    if (fd < 0)
        return false;

    const unsigned char tx = command;
    if (write(fd, &tx, 1) != 1)
        return false;

    QElapsedTimer overall;
    QElapsedTimer quiet;
    overall.start();
    quiet.start();
    bool gotAny = false;
    while (overall.elapsed() < 900 && (!gotAny || quiet.elapsed() < quietLimitMs))
    {
        fd_set set;
        FD_ZERO(&set);
        FD_SET(fd, &set);
        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = (quietLimitMs <= 20) ? 5000 : 30000;

        const int ready = select(fd + 1, &set, NULL, NULL, &timeout);
        if (ready < 0)
            break;
        if (ready == 0)
            continue;

        unsigned char buffer[64];
        const ssize_t count = read(fd, buffer, sizeof(buffer));
        if (count > 0)
        {
            response.append(reinterpret_cast<const char*>(buffer), int(count));
            gotAny = true;
            quiet.restart();
        }
    }
    return gotAny;
#endif
}

static bool readMode4Word(MappedSerialContext &transport, quint8 command, quint16 *value)
{
    auto *info=transport.info;
    if (!transport.timingsOk || !info || !value || !mems_is_connected(info))
        return false;

    QByteArray response;
#ifdef WIN32
    HANDLE h = info->sd;
    if (h == INVALID_HANDLE_VALUE || h == NULL)
        return false;

    COMMTIMEOUTS oldTimeouts;
    if (!GetCommTimeouts(h, &oldTimeouts))
        return false;

    COMMTIMEOUTS timeouts = oldTimeouts;
    timeouts.ReadIntervalTimeout = 1;
    timeouts.ReadTotalTimeoutConstant = 12;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 60;
    timeouts.WriteTotalTimeoutMultiplier = 0;
    if (!SetCommTimeouts(h, &timeouts))
        return false;
    const auto restoreTimings=[&](){
        if (!SetCommTimeouts(h, &oldTimeouts)) {
            transport.timingsOk=false;
            return false;
        }
        return true;
    };

    if (!PurgeComm(h, PURGE_RXCLEAR))
    {
        restoreTimings();
        return false;
    }

    const unsigned char tx = command;
    DWORD written = 0;
    if (!(transport.benchTrace ? ecu_trace_write_file(h,&tx,1,&written,NULL) : WriteFile(h,&tx,1,&written,NULL)) || written != 1)
    {
        restoreTimings();
        return false;
    }

    const int expected = int(MemsMode4Reply::wireSize(transport.localEcho));
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 120 && response.size() < expected)
    {
        unsigned char rx = 0;
        DWORD count = 0;
        if (!(transport.benchTrace ? ecu_trace_read_file(h,&rx,1,&count,NULL) : ReadFile(h,&rx,1,&count,NULL)))
            break;
        if (count == 0)
            continue;

        response.append(char(rx));
        if (response.size() == expected)
            break;
    }

    return restoreTimings() && parseExactWordReply(response,command,transport.localEcho,value);
#else
    const int fd = info->sd;
    if (fd < 0)
        return false;

    const unsigned char tx = command;
    if (write(fd, &tx, 1) != 1)
        return false;

    QElapsedTimer timer;
    timer.start();
    const int expected=int(MemsMode4Reply::wireSize(transport.localEcho));
    while (timer.elapsed() < 120 && response.size() < expected)
    {
        fd_set set;
        FD_ZERO(&set);
        FD_SET(fd, &set);
        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = 12000;

        const int ready = select(fd + 1, &set, NULL, NULL, &timeout);
        if (ready <= 0)
            continue;

        unsigned char rx = 0;
        if (read(fd, &rx, 1) != 1)
            continue;

        response.append(char(rx));
        if (response.size() == expected)
            break;
    }
    return parseExactWordReply(response,command,transport.localEcho,value);
#endif
}

static bool selectMode4Block(MappedSerialContext &transport, quint8 block)
{
    QByteArray response;
    // A KKL cable's own echo cannot by itself acknowledge a block selection.
    const auto acknowledged=[&](quint8 value){
        return exactEchoReply(response,value) &&
            transport.echoKnown && response.size()==(transport.localEcho?2:1);
    };
    if (!exchangeByte(transport, 0xDC, response, 20) || !acknowledged(0xDC))
        return false;
    if (!exchangeByte(transport, block, response, 20) || !acknowledged(block))
        return false;
    return true;
}

static bool confirmMappedMode(MappedSerialContext &transport,const QByteArray &response,quint8 mode)
{
    return MemsMode4Reply::confirmModeEcho(reinterpret_cast<const std::uint8_t*>(response.constData()),
        std::size_t(response.size()),mode,transport.echoKnown,transport.localEcho);
}
static bool readMode(MappedSerialContext &transport, quint8 expectedMode)
{
    QByteArray response;
    return exchangeByte(transport, 0xF0, response, 30) && confirmMappedMode(transport,response,expectedMode);
}

static bool restoreNormalSession(MappedSerialContext &transport)
{
    QByteArray response;
    exchangeByte(transport, 0xF5, response, 30);
    if (!readMode(transport, 0x14))
        return false;

    exchangeByte(transport, 0xF4, response, 30);
    return readMode(transport, 0x50);
}

static bool ensureNormalSession(MappedSerialContext &transport)
{
    QByteArray response;
    if (!exchangeByte(transport, 0xF0, response, 30))
        return false;

    quint8 mode = 0;
    if (!decodeKnownModeReply(response, &mode) ||
        !confirmMappedMode(transport,response,mode))
        return false;
    if (mode == 0x50)
        return true;
    return restoreNormalSession(transport);
}

static bool enterMode4(MappedSerialContext &transport)
{
    QByteArray response;
    exchangeByte(transport, 0xF5, response, 30);
    if (!readMode(transport, 0x14))
        return false;
    if (!exchangeByte(transport, 0xC4, response, 30))
        return false;
    return readMode(transport, 0x1E);
}

static bool readMappedWordInBlock(MappedSerialContext &transport, quint16 address, quint8 selectedBlock,
                                  quint16 *value)
{
    if (!value || (address & 0x0001u) != 0 || quint8(address >> 8) != selectedBlock)
        return false;
    const quint8 command = quint8((address & 0x00FFu) >> 1);
    return readMode4Word(transport, command, value);
}

static bool readMappedByteInBlock(MappedSerialContext &transport, quint16 address, quint8 selectedBlock,
                                  quint8 *value)
{
    if (!value || quint8(address >> 8) != selectedBlock)
        return false;

    const quint16 alignedAddress = quint16(address & 0xFFFEu);
    quint16 word = 0;
    if (!readMappedWordInBlock(transport, alignedAddress, selectedBlock, &word))
        return false;

    *value = (address & 0x0001u)
        ? quint8((word >> 8) & 0x00FFu)
        : quint8(word & 0x00FFu);
    return true;
}
