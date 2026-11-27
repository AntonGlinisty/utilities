class CacheCoherencyProtocol {
    enum State{};
};

class MSIProtocol : public CacheCoherencyProtocol {
  public:
    enum State {
        Modified,
        Shared,
        Invalid,
    };
};

class MESIProtocol : public CacheCoherencyProtocol {
  public:
    enum State {
        Modified,
        Exclusive,
        Shared,
        Invalid,
    };
};

class MOESIProtocol : public CacheCoherencyProtocol {
  public:
    enum State {
        Modified,
        Owned,
        Exclusive,
        Shared,
        Invalid,
    };
};
