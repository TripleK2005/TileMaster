#pragma once
#include <vector>

struct TilePosition
{
    int x, y, z;
};

class PredefinedLayouts
{
public:
    static std::vector<TilePosition> getLayout(int numTriplets);

private:
    static std::vector<TilePosition> getEasyLayout(int triplets);
    static std::vector<TilePosition> getMediumLayout(int triplets);
    static std::vector<TilePosition> getMediumTurtle(int triplets);
    static std::vector<TilePosition> getHardLayout(int triplets);
    static std::vector<TilePosition> getHardFortress(int triplets);

    // Generated Maps
    static std::vector<TilePosition> getEasyLayoutV1(int triplets);
    static std::vector<TilePosition> getEasyLayoutV2(int triplets);
    static std::vector<TilePosition> getEasyLayoutV3(int triplets);
    static std::vector<TilePosition> getEasyLayoutV4(int triplets);
    static std::vector<TilePosition> getEasyLayoutV5(int triplets);
    static std::vector<TilePosition> getEasyLayoutV6(int triplets);
    static std::vector<TilePosition> getEasyLayoutV7(int triplets);
    static std::vector<TilePosition> getEasyLayoutV8(int triplets);
    static std::vector<TilePosition> getEasyLayoutV9(int triplets);
    static std::vector<TilePosition> getEasyLayoutV10(int triplets);

    static std::vector<TilePosition> getMediumLayoutV1(int triplets);
    static std::vector<TilePosition> getMediumLayoutV2(int triplets);
    static std::vector<TilePosition> getMediumLayoutV3(int triplets);
    static std::vector<TilePosition> getMediumLayoutV4(int triplets);
    static std::vector<TilePosition> getMediumLayoutV5(int triplets);
    static std::vector<TilePosition> getMediumLayoutV6(int triplets);
    static std::vector<TilePosition> getMediumLayoutV7(int triplets);
    static std::vector<TilePosition> getMediumLayoutV8(int triplets);
    static std::vector<TilePosition> getMediumLayoutV9(int triplets);
    static std::vector<TilePosition> getMediumLayoutV10(int triplets);

    static std::vector<TilePosition> getHardLayoutV1(int triplets);
    static std::vector<TilePosition> getHardLayoutV2(int triplets);
    static std::vector<TilePosition> getHardLayoutV3(int triplets);
    static std::vector<TilePosition> getHardLayoutV4(int triplets);
    static std::vector<TilePosition> getHardLayoutV5(int triplets);
    static std::vector<TilePosition> getHardLayoutV6(int triplets);
    static std::vector<TilePosition> getHardLayoutV7(int triplets);
    static std::vector<TilePosition> getHardLayoutV8(int triplets);
    static std::vector<TilePosition> getHardLayoutV9(int triplets);
    static std::vector<TilePosition> getHardLayoutV10(int triplets);
};
