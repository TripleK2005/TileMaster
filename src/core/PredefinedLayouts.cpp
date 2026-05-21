#include "PredefinedLayouts.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <vector>

std::vector<TilePosition> PredefinedLayouts::getEasyLayout(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x)
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
  };
  addRect(5, 5, 0, 0, 0);
  addRect(4, 4, 1, 1, 1);
  addRect(3, 3, 2, 2, 2);
  addRect(2, 2, 3, 3, 3);
  return positions;
}
std::vector<TilePosition> PredefinedLayouts::getMediumLayout(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x)
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
  };
  addRect(8, 8, 0, 0, 0);
  addRect(7, 7, 1, 1, 1);
  addRect(6, 6, 2, 2, 2);
  addRect(5, 5, 3, 3, 3);
  addRect(4, 4, 4, 4, 4);
  addRect(3, 3, 5, 5, 5);
  addRect(2, 2, 6, 6, 6);
  addRect(1, 1, 7, 7, 7);
  return positions;
}
std::vector<TilePosition> PredefinedLayouts::getHardLayout(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x)
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
  };
  addRect(9, 9, 0, 0, 0);
  addRect(8, 8, 1, 1, 1);
  addRect(7, 7, 2, 2, 2);
  addRect(6, 6, 3, 3, 3);
  addRect(5, 5, 4, 4, 4);
  addRect(4, 4, 5, 5, 5);
  addRect(3, 3, 6, 6, 6);
  addRect(2, 2, 7, 7, 7);
  addRect(1, 1, 8, 8, 8);
  return positions;
}
std::vector<TilePosition> PredefinedLayouts::getMediumTurtle(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x)
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
  };
  addRect(10, 8, 2, 2, 0);
  addRect(8, 6, 4, 4, 1);
  addRect(6, 4, 6, 6, 2);
  addRect(4, 2, 8, 8, 3);
  addRect(2, 2, 10, 0, 0);
  addRect(2, 2, 10, 0, 1);
  addRect(2, 2, 10, 16, 0);
  addRect(2, 2, 0, 2, 0);
  addRect(2, 2, 0, 2, 1);
  addRect(2, 2, 0, 14, 0);
  addRect(2, 2, 0, 14, 1);
  addRect(2, 2, 20, 2, 0);
  addRect(2, 2, 20, 2, 1);
  addRect(2, 2, 20, 14, 0);
  addRect(2, 2, 20, 14, 1);
  return positions;
}
std::vector<TilePosition> PredefinedLayouts::getHardFortress(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y)
      for (int x = 0; x < w; ++x)
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
  };
  addRect(9, 9, 0, 0, 0);
  auto addHollowRing = [&](int w, int h, int ox, int oy, int t, int z) {
    addRect(w, t, ox, oy, z);
    addRect(w, t, ox, oy + (h - t) * 2, z);
    addRect(t, h - 2 * t, ox, oy + t * 2, z);
    addRect(t, h - 2 * t, ox + (w - t) * 2, oy + t * 2, z);
  };
  addHollowRing(9, 9, 0, 0, 2, 1);
  addHollowRing(9, 9, 0, 0, 2, 2);
  addHollowRing(9, 9, 0, 0, 2, 3);
  addRect(5, 5, 4, 4, 1);
  addRect(3, 3, 6, 6, 2);
  addRect(1, 1, 8, 8, 3);
  addRect(1, 1, 8, 8, 4);
  return positions;
}

// --- GENERATED MAPS ---
// --- EASY MAPS (54) ---
std::vector<TilePosition> PredefinedLayouts::getEasyLayoutV1(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(3, 3, 0, 1, 0);
  addRect(3, 3, 4, 1, 0);
  addRect(3, 3, 0, 1, 1);
  addRect(3, 3, 4, 1, 1);
  addRect(3, 3, 0, 1, 2);
  addRect(3, 3, 4, 1, 2);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getEasyLayoutV2(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(2, 2, 4, 4, 0);
  addRect(1, 1, 4, 4, 1);
  addRect(5, 3, 0, 0, 2);
  addRect(4, 2, 2, 2, 3);
  addRect(2, 4, 4, 2, 4);
  addRect(3, 3, 0, 0, 5);
  addRect(3, 3, 4, 0, 5);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getEasyLayoutV3(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(2, 2, 4, 4, 0);
  addRect(2, 2, 4, 4, 1);
  addRect(1, 1, 4, 4, 2);
  addRect(1, 1, 4, 4, 3);
  addRect(1, 1, 4, 4, 4);
  addRect(1, 1, 4, 4, 5);
  addRect(1, 1, 4, 4, 6);
  addRect(1, 1, 4, 4, 7);
  addRect(1, 1, 4, 4, 8);
  addRect(5, 3, 0, 2, 9);
  addRect(4, 2, 2, 2, 10);
  addRect(4, 2, 2, 2, 11);
  addRect(4, 2, 2, 2, 12);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getEasyLayoutV4(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(2, 2, 3, 3, 0);
  addRect(2, 2, 3, 3, 1);
  addRect(2, 2, 3, 3, 2);
  addRect(2, 2, 3, 3, 3);
  addRect(2, 2, 3, 3, 4);
  addRect(1, 1, 4, 4, 5);
  addRect(1, 1, 4, 4, 6);
  addRect(1, 1, 4, 4, 7);
  // Modified to align properly without fractional gaps (using even coordinates
  // for offsets if possible, or exactly abutting)
  addRect(5, 3, 0, 0, 8); // Changed from 0, 1 -> 0, 0
  addRect(2, 4, 6, 0,
          9); // Changed from 2, 1 -> 6, 0 (align to right side of 5x3 rect)
  addRect(2, 4, 6, 0, 10);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getEasyLayoutV5(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(3, 3, 2, 2, 0);
  addRect(2, 2, 3, 3, 1);
  addRect(1, 1, 4, 4, 2);
  addRect(1, 1, 4, 4, 3);
  addRect(5, 3, 0, 1, 4);
  addRect(4, 2, 1, 2, 5);
  addRect(4, 2, 1, 2, 6);
  addRect(2, 4, 2, 1, 7);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getEasyLayoutV6(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(3, 3, 2, 2, 0);
  addRect(2, 2, 3, 3, 1);
  addRect(2, 2, 3, 3, 2);
  addRect(2, 2, 3, 3, 3);
  addRect(2, 2, 3, 3, 4);
  addRect(2, 2, 3, 3, 5);
  addRect(2, 2, 3, 3, 6);
  addRect(2, 2, 3, 3, 7);
  addRect(1, 1, 4, 4, 8);
  addRect(1, 1, 4, 4, 9);
  addRect(5, 3, 0, 1, 10);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getEasyLayoutV7(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(3, 3, 2, 2, 0);
  addRect(3, 3, 2, 2, 1);
  addRect(2, 2, 3, 3, 2);
  addRect(2, 2, 3, 3, 3);
  addRect(2, 2, 3, 3, 4);
  addRect(2, 2, 3, 3, 5);
  addRect(2, 2, 3, 3, 6);
  addRect(2, 2, 3, 3, 7);
  addRect(1, 1, 4, 4, 8);
  addRect(1, 1, 4, 4, 9);
  addRect(1, 1, 4, 4, 10);
  addRect(1, 1, 4, 4, 11);
  addRect(4, 2, 1, 2, 12);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getEasyLayoutV8(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(4, 4, 1, 1, 0);
  addRect(1, 1, 4, 4, 1);
  addRect(1, 1, 4, 4, 2);
  addRect(1, 1, 4, 4, 3);
  addRect(1, 1, 4, 4, 4);
  addRect(1, 1, 4, 4, 5);
  addRect(1, 1, 4, 4, 6);
  addRect(1, 1, 4, 4, 7);
  addRect(1, 1, 4, 4, 8);
  addRect(5, 3, 0, 1, 9);
  addRect(3, 5, 1, 0, 10);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getEasyLayoutV9(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(4, 4, 1, 1, 0);
  addRect(3, 3, 2, 2, 1);
  addRect(2, 2, 3, 3, 2);
  addRect(1, 1, 4, 4, 3);
  addRect(1, 1, 4, 4, 4);
  addRect(5, 3, 0, 1, 5);
  addRect(2, 4, 2, 1, 6);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getEasyLayoutV10(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(5, 5, 0, 0, 0);
  addRect(1, 1, 4, 4, 1);
  addRect(1, 1, 4, 4, 2);
  addRect(1, 1, 4, 4, 3);
  addRect(2, 4, 2, 1, 4);
  addRect(3, 3, 0, 1, 5);
  addRect(3, 3, 4, 1, 5);
  return positions;
}

// --- MEDIUM MAPS (204) ---
std::vector<TilePosition> PredefinedLayouts::getMediumLayoutV1(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(6, 10, 2, 0, 0);
  addRect(2, 2, 0, 0, 1);
  addRect(2, 2, 14, 0, 1);
  addRect(2, 2, 0, 14, 1);
  addRect(2, 2, 14, 14, 1);
  addRect(2, 2, 0, 0, 2);
  addRect(2, 2, 14, 0, 2);
  addRect(2, 2, 0, 14, 2);
  addRect(2, 2, 14, 14, 2);
  addRect(2, 2, 0, 0, 3);
  addRect(2, 2, 14, 0, 3);
  addRect(2, 2, 0, 14, 3);
  addRect(2, 2, 14, 14, 3);
  addRect(2, 2, 0, 0, 4);
  addRect(2, 2, 14, 0, 4);
  addRect(2, 2, 0, 14, 4);
  addRect(2, 2, 14, 14, 4);
  addRect(2, 2, 0, 0, 5);
  addRect(2, 2, 14, 0, 5);
  addRect(2, 2, 0, 14, 5);
  addRect(2, 2, 14, 14, 5);
  addRect(2, 2, 0, 0, 6);
  addRect(2, 2, 14, 0, 6);
  addRect(2, 2, 0, 14, 6);
  addRect(2, 2, 14, 14, 6);
  addRect(2, 2, 0, 0, 7);
  addRect(2, 2, 14, 0, 7);
  addRect(2, 2, 0, 14, 7);
  addRect(2, 2, 14, 14, 7);
  addRect(2, 2, 0, 0, 8);
  addRect(2, 2, 14, 0, 8);
  addRect(2, 2, 0, 14, 8);
  addRect(2, 2, 14, 14, 8);
  addRect(2, 2, 0, 0, 9);
  addRect(2, 2, 14, 0, 9);
  addRect(2, 2, 0, 14, 9);
  addRect(2, 2, 14, 14, 9);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getMediumLayoutV2(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(2, 2, 8, 8, 0);
  addRect(2, 2, 8, 8, 1);
  addRect(2, 2, 8, 8, 2);
  addRect(2, 2, 8, 8, 3);
  addRect(2, 2, 8, 8, 4);
  addRect(2, 2, 8, 8, 5);
  addRect(2, 2, 8, 8, 6);
  addRect(4, 8, 4, 2, 7);
  addRect(4, 8, 4, 2, 8);
  addRect(4, 8, 4, 2, 9);
  addRect(4, 8, 4, 2, 10);
  addRect(4, 8, 4, 2, 11);
  addRect(2, 2, 0, 0, 12);
  addRect(2, 2, 14, 0, 12);
  addRect(2, 2, 0, 14, 12);
  addRect(2, 2, 14, 14, 12);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getMediumLayoutV3(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(4, 4, 6, 6, 0);
  addRect(2, 2, 8, 8, 1);
  addRect(2, 2, 8, 8, 2);
  addRect(2, 2, 8, 8, 3);
  addRect(2, 2, 8, 8, 4);
  addRect(2, 2, 8, 8, 5);
  addRect(2, 2, 8, 8, 6);
  addRect(2, 2, 8, 8, 7);
  addRect(8, 4, 2, 4, 8);
  addRect(4, 4, 0, 0, 9);
  addRect(4, 4, 12, 0, 9);
  addRect(4, 4, 0, 12, 9);
  addRect(4, 4, 12, 12, 9);
  addRect(4, 4, 0, 0, 10);
  addRect(4, 4, 12, 0, 10);
  addRect(4, 4, 0, 12, 10);
  addRect(4, 4, 12, 12, 10);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getMediumLayoutV4(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(4, 4, 6, 6, 0);
  addRect(4, 4, 6, 6, 1);
  addRect(4, 4, 6, 6, 2);
  addRect(10, 6, 0, 2, 3);
  addRect(8, 4, 2, 4, 4);
  addRect(8, 4, 2, 4, 5);
  addRect(4, 8, 4, 2, 6);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getMediumLayoutV5(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(4, 4, 6, 6, 0);
  addRect(4, 4, 6, 6, 1);
  addRect(4, 4, 6, 6, 2);
  addRect(4, 4, 6, 6, 3);
  addRect(4, 4, 6, 6, 4);
  addRect(4, 4, 6, 6, 5);
  addRect(4, 4, 6, 6, 6);
  addRect(10, 6, 0, 2, 7);
  addRect(4, 8, 4, 2, 8);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getMediumLayoutV6(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(6, 6, 4, 4, 0);
  addRect(4, 4, 6, 6, 1);
  addRect(2, 2, 8, 8, 2);
  addRect(2, 2, 8, 8, 3);
  addRect(2, 2, 8, 8, 4);
  addRect(2, 2, 8, 8, 5);
  addRect(10, 6, 0, 2, 6);
  addRect(10, 6, 0, 2, 7);
  addRect(2, 2, 0, 0, 8);
  addRect(2, 2, 14, 0, 8);
  addRect(2, 2, 0, 14, 8);
  addRect(2, 2, 14, 14, 8);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getMediumLayoutV7(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(6, 6, 4, 4, 0);
  addRect(6, 6, 4, 4, 1);
  addRect(2, 2, 8, 8, 2);
  addRect(4, 8, 4, 2, 3);
  addRect(2, 2, 0, 0, 4);
  addRect(2, 2, 14, 0, 4);
  addRect(2, 2, 0, 14, 4);
  addRect(2, 2, 14, 14, 4);
  addRect(2, 2, 0, 0, 5);
  addRect(2, 2, 14, 0, 5);
  addRect(2, 2, 0, 14, 5);
  addRect(2, 2, 14, 14, 5);
  addRect(2, 2, 0, 0, 6);
  addRect(2, 2, 14, 0, 6);
  addRect(2, 2, 0, 14, 6);
  addRect(2, 2, 14, 14, 6);
  addRect(2, 2, 0, 0, 7);
  addRect(2, 2, 14, 0, 7);
  addRect(2, 2, 0, 14, 7);
  addRect(2, 2, 14, 14, 7);
  addRect(2, 2, 0, 0, 8);
  addRect(2, 2, 14, 0, 8);
  addRect(2, 2, 0, 14, 8);
  addRect(2, 2, 14, 14, 8);
  addRect(2, 2, 0, 0, 9);
  addRect(2, 2, 14, 0, 9);
  addRect(2, 2, 0, 14, 9);
  addRect(2, 2, 14, 14, 9);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getMediumLayoutV8(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(6, 6, 4, 4, 0);
  addRect(6, 6, 4, 4, 1);
  addRect(6, 6, 4, 4, 2);
  addRect(2, 2, 8, 8, 3);
  addRect(10, 6, 0, 2, 4);
  addRect(2, 2, 0, 0, 5);
  addRect(2, 2, 14, 0, 5);
  addRect(2, 2, 0, 14, 5);
  addRect(2, 2, 14, 14, 5);
  addRect(2, 2, 0, 0, 6);
  addRect(2, 2, 14, 0, 6);
  addRect(2, 2, 0, 14, 6);
  addRect(2, 2, 14, 14, 6);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getMediumLayoutV9(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(8, 8, 2, 2, 0);
  addRect(4, 4, 6, 6, 1);
  addRect(2, 2, 8, 8, 2);
  addRect(2, 2, 8, 8, 3);
  addRect(2, 2, 8, 8, 4);
  addRect(2, 2, 8, 8, 5);
  addRect(6, 10, 2, 0, 6);
  addRect(8, 4, 2, 4, 7);
  addRect(2, 2, 0, 0, 8);
  addRect(2, 2, 14, 0, 8);
  addRect(2, 2, 0, 14, 8);
  addRect(2, 2, 14, 14, 8);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getMediumLayoutV10(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(8, 8, 2, 2, 0);
  addRect(6, 6, 4, 4, 1);
  addRect(6, 6, 4, 4, 2);
  addRect(2, 2, 8, 8, 3);
  addRect(2, 2, 8, 8, 4);
  addRect(2, 2, 8, 8, 5);
  addRect(2, 2, 8, 8, 6);
  addRect(2, 2, 8, 8, 7);
  addRect(2, 2, 8, 8, 8);
  addRect(2, 2, 8, 8, 9);
  addRect(2, 2, 8, 8, 10);
  addRect(2, 2, 8, 8, 11);
  addRect(4, 8, 4, 2, 12);
  return positions;
}

// --- HARD MAPS (285) ---
std::vector<TilePosition> PredefinedLayouts::getHardLayoutV1(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(1, 1, 10, 10, 0);
  addRect(1, 1, 10, 10, 1);
  addRect(1, 1, 10, 10, 2);
  addRect(1, 1, 10, 10, 3);
  addRect(1, 1, 10, 10, 4);
  addRect(9, 2, 2, 2, 5);
  addRect(9, 2, 2, 9, 5);
  addRect(2, 5, 2, 4, 5);
  addRect(2, 5, 9, 4, 5);
  addRect(9, 2, 2, 2, 6);
  addRect(9, 2, 2, 9, 6);
  addRect(2, 5, 2, 4, 6);
  addRect(2, 5, 9, 4, 6);
  addRect(9, 2, 2, 2, 7);
  addRect(9, 2, 2, 9, 7);
  addRect(2, 5, 2, 4, 7);
  addRect(2, 5, 9, 4, 7);
  addRect(9, 2, 2, 2, 8);
  addRect(9, 2, 2, 9, 8);
  addRect(2, 5, 2, 4, 8);
  addRect(2, 5, 9, 4, 8);
  addRect(9, 2, 2, 2, 9);
  addRect(9, 2, 2, 9, 9);
  addRect(2, 5, 2, 4, 9);
  addRect(2, 5, 9, 4, 9);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getHardLayoutV2(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(3, 3, 8, 8, 0);
  addRect(3, 3, 8, 8, 1);
  addRect(3, 3, 8, 8, 2);
  addRect(3, 3, 8, 8, 3);
  addRect(1, 1, 10, 10, 4);
  addRect(1, 1, 10, 10, 5);
  addRect(3, 9, 4, 2, 6);
  addRect(3, 9, 4, 2, 7);
  addRect(3, 9, 4, 2, 8);
  addRect(3, 9, 4, 2, 9);
  addRect(3, 9, 4, 2, 10);
  addRect(9, 2, 2, 2, 11);
  addRect(9, 2, 2, 9, 11);
  addRect(2, 5, 2, 4, 11);
  addRect(2, 5, 9, 4, 11);
  addRect(9, 2, 2, 2, 12);
  addRect(9, 2, 2, 9, 12);
  addRect(2, 5, 2, 4, 12);
  addRect(2, 5, 9, 4, 12);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getHardLayoutV3(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(5, 5, 6, 6, 0);
  addRect(3, 3, 8, 8, 1);
  addRect(3, 3, 8, 8, 2);
  addRect(3, 3, 8, 8, 3);
  addRect(3, 3, 8, 8, 4);
  addRect(1, 1, 10, 10, 5);
  addRect(1, 1, 10, 10, 6);
  addRect(1, 1, 10, 10, 7);
  addRect(1, 1, 10, 10, 8);
  addRect(5, 11, 3, 0, 9);
  addRect(5, 11, 3, 0, 10);
  addRect(5, 11, 3, 0, 11);
  addRect(5, 11, 3, 0, 12);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getHardLayoutV4(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(5, 5, 6, 6, 0);
  addRect(5, 5, 6, 6, 1);
  addRect(5, 5, 6, 6, 2);
  addRect(5, 5, 6, 6, 3);
  addRect(5, 5, 6, 6, 4);
  addRect(3, 3, 8, 8, 5);
  addRect(3, 3, 8, 8, 6);
  addRect(1, 1, 10, 10, 7);
  addRect(1, 1, 10, 10, 8);
  addRect(1, 1, 10, 10, 9);
  addRect(9, 3, 2, 4, 10);
  addRect(9, 2, 2, 2, 11);
  addRect(9, 2, 2, 9, 11);
  addRect(2, 5, 2, 4, 11);
  addRect(2, 5, 9, 4, 11);
  addRect(9, 2, 2, 2, 12);
  addRect(9, 2, 2, 9, 12);
  addRect(2, 5, 2, 4, 12);
  addRect(2, 5, 9, 4, 12);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getHardLayoutV5(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(7, 7, 4, 4, 0);
  addRect(5, 5, 6, 6, 1);
  addRect(3, 3, 8, 8, 2);
  addRect(3, 3, 8, 8, 3);
  addRect(1, 1, 10, 10, 4);
  addRect(11, 5, 0, 3, 5);
  addRect(11, 5, 0, 3, 6);
  addRect(5, 11, 3, 0, 7);
  addRect(9, 3, 2, 4, 8);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getHardLayoutV6(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(7, 7, 4, 4, 0);
  addRect(7, 7, 4, 4, 1);
  addRect(3, 3, 8, 8, 2);
  addRect(3, 3, 8, 8, 3);
  addRect(1, 1, 10, 10, 4);
  addRect(1, 1, 10, 10, 5);
  addRect(1, 1, 10, 10, 6);
  addRect(1, 1, 10, 10, 7);
  addRect(11, 5, 0, 3, 8);
  addRect(11, 5, 0, 3, 9);
  addRect(5, 11, 3, 0, 10);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getHardLayoutV7(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(7, 7, 4, 4, 0);
  addRect(7, 7, 4, 4, 1);
  addRect(7, 7, 4, 4, 2);
  addRect(5, 5, 6, 6, 3);
  addRect(1, 1, 10, 10, 4);
  addRect(1, 1, 10, 10, 5);
  addRect(1, 1, 10, 10, 6);
  addRect(1, 1, 10, 10, 7);
  addRect(5, 11, 3, 0, 8);
  addRect(9, 3, 2, 4, 9);
  addRect(9, 3, 2, 4, 10);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getHardLayoutV8(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(9, 9, 2, 2, 0);
  addRect(5, 5, 6, 6, 1);
  addRect(3, 3, 8, 8, 2);
  addRect(3, 3, 8, 8, 3);
  addRect(3, 3, 8, 8, 4);
  addRect(3, 3, 8, 8, 5);
  addRect(1, 1, 10, 10, 6);
  addRect(1, 1, 10, 10, 7);
  addRect(1, 1, 10, 10, 8);
  addRect(1, 1, 10, 10, 9);
  addRect(1, 1, 10, 10, 10);
  addRect(11, 5, 0, 3, 11);
  addRect(3, 9, 4, 2, 12);
  addRect(9, 2, 2, 2, 13);
  addRect(9, 2, 2, 9, 13);
  addRect(2, 5, 2, 4, 13);
  addRect(2, 5, 9, 4, 13);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getHardLayoutV9(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(9, 9, 2, 2, 0);
  addRect(7, 7, 4, 4, 1);
  addRect(7, 7, 4, 4, 2);
  addRect(5, 5, 6, 6, 3);
  addRect(3, 3, 8, 8, 4);
  addRect(3, 3, 8, 8, 5);
  addRect(3, 3, 8, 8, 6);
  addRect(3, 3, 8, 8, 7);
  addRect(3, 3, 8, 8, 8);
  addRect(3, 3, 8, 8, 9);
  addRect(9, 3, 2, 4, 10);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getHardLayoutV10(int triplets) {
  std::vector<TilePosition> positions;
  auto addRect = [&](int w, int h, int ox, int oy, int z) {
    for (int y = 0; y < h; ++y) {
      for (int x = 0; x < w; ++x) {
        positions.push_back({x * 2 + ox, y * 2 + oy, z});
      }
    }
  };
  addRect(11, 11, 0, 0, 0);
  addRect(5, 5, 6, 6, 1);
  addRect(1, 1, 10, 10, 2);
  addRect(1, 1, 10, 10, 3);
  addRect(1, 1, 10, 10, 4);
  addRect(5, 11, 3, 0, 5);
  addRect(9, 3, 2, 4, 6);
  addRect(3, 9, 4, 2, 7);
  addRect(3, 9, 4, 2, 8);
  return positions;
}

std::vector<TilePosition> PredefinedLayouts::getLayout(int numTriplets) {
  static bool seeded = false;
  if (!seeded) {
    srand(time(NULL));
    seeded = true;
  }
  int r = rand() % 100; // Use broader random

  if (numTriplets <= 40) {
    switch (r % 11) {
    case 0:
      return getEasyLayout(numTriplets);
    case 1:
      return getEasyLayoutV1(numTriplets);
    case 2:
      return getEasyLayoutV2(numTriplets);
    case 3:
      return getEasyLayoutV3(numTriplets);
    case 4:
      return getEasyLayoutV4(numTriplets);
    case 5:
      return getEasyLayoutV5(numTriplets);
    case 6:
      return getEasyLayoutV6(numTriplets);
    case 7:
      return getEasyLayoutV7(numTriplets);
    case 8:
      return getEasyLayoutV8(numTriplets);
    case 9:
      return getEasyLayoutV9(numTriplets);
    case 10:
      return getEasyLayoutV10(numTriplets);
    default:
      return getEasyLayout(numTriplets);
    }
  } else if (numTriplets <= 80) {
    switch (r % 12) {
    case 0:
      return getMediumLayout(numTriplets);
    case 1:
      return getMediumTurtle(numTriplets);
    case 2:
      return getMediumLayoutV1(numTriplets);
    case 3:
      return getMediumLayoutV2(numTriplets);
    case 4:
      return getMediumLayoutV3(numTriplets);
    case 5:
      return getMediumLayoutV4(numTriplets);
    case 6:
      return getMediumLayoutV5(numTriplets);
    case 7:
      return getMediumLayoutV6(numTriplets);
    case 8:
      return getMediumLayoutV7(numTriplets);
    case 9:
      return getMediumLayoutV8(numTriplets);
    case 10:
      return getMediumLayoutV9(numTriplets);
    case 11:
      return getMediumLayoutV10(numTriplets);
    default:
      return getMediumLayout(numTriplets);
    }
  } else {
    switch (r % 12) {
    case 0:
      return getHardLayout(numTriplets);
    case 1:
      return getHardFortress(numTriplets);
    case 2:
      return getHardLayoutV1(numTriplets);
    case 3:
      return getHardLayoutV2(numTriplets);
    case 4:
      return getHardLayoutV3(numTriplets);
    case 5:
      return getHardLayoutV4(numTriplets);
    case 6:
      return getHardLayoutV5(numTriplets);
    case 7:
      return getHardLayoutV6(numTriplets);
    case 8:
      return getHardLayoutV7(numTriplets);
    case 9:
      return getHardLayoutV8(numTriplets);
    case 10:
      return getHardLayoutV9(numTriplets);
    case 11:
      return getHardLayoutV10(numTriplets);
    default:
      return getHardLayout(numTriplets);
    }
  }
}
