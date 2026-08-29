#ifndef HAZARD_GRIDHANDLER_HPP
#define HAZARD_GRIDHANDLER_HPP

#include "HazardTypedef.hpp"

class SceneClassCameraBase;

class GridHandler {

public:
  GridHandler();
  virtual ~GridHandler();

  void InitializeGridMaps(int32_t, int32_t);
  int32_t HasVisibleTileInRectangularRegion(int32_t param_1, int32_t param_2, int32_t param_3, int32_t param_4);
  void SetCollisionValueInRectangularRegion(int32_t coord1, int32_t coord2, int32_t length1, int32_t length2, int16_t trackCounter);
  int32_t HasUnoccupiedTileInRectangularRegion(int32_t param_1, int32_t param_2, int32_t param_3, int32_t param_4);
  int32_t HasUnoccupiedTileExcludingTypeInRectangularRegion(int32_t pos1, int32_t pos2, int32_t const1, int32_t const2, int32_t const3);
  int32_t GetCollisionMapValueAtCoordindate(int32_t param_1, int32_t param_2);
  void SetVisibilityAtPosition(int32_t param_1, int32_t param_2, int32_t param_3);
  void UpdateVisibilityRendering(uint32_t param_1, uint32_t param_2, SceneClassCameraBase* cameraBase, int32_t param_4);

  __forceinline void __InlineSetTileAttributesAndCollision2x2(int32_t gridX, int32_t gridY, byte attribute, int16_t collision) {
    int32_t loopX;
    int32_t loopY;
    for (loopY = 0; loopY < 2; loopY++) {
      for (loopX = 0; loopX < 2; loopX++) {
        this->PaddedGridMap_TileAttributes[gridY + loopY][gridX + loopX] = attribute;
        this->PaddedGridMap_Collision[gridY + loopY][gridX + loopX] = collision;
      }
    }
  }

  __forceinline void __InlineSetTileAttribute(int32_t row, int32_t col, byte value) {
    this->PaddedGridMap_TileAttributes[row][col] = value;
  }

  __forceinline void __InlineSetCollision(int32_t row, int32_t col, int16_t value) {
    this->PaddedGridMap_Collision[row][col] = value;
  }

  __forceinline void __InlineSetLineOfSight2x2(int32_t gridX, int32_t gridY, byte value) {
    int32_t loopX;
    int32_t loopY;
    for (loopY = 0; loopY < 2; loopY++) {
      for (loopX = 0; loopX < 2; loopX++) {
        this->PaddedGridMap_LineOfSight[(loopY + gridY) >> 1][(loopX + gridX) >> 1] = value;
      }
    }
  }

  byte** PaddedGridMap_Visibility;
  byte** PaddedGridMap_TileAttributes;
  byte** PaddedGridMap_LineOfSight;
  int16_t** PaddedGridMap_Collision;
  int32_t mapWidthTilesPlusPadding;
  int32_t mapHeightTilesPlusPadding;
};

#endif
