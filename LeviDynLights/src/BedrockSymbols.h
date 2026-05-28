#pragma once
#include "BedrockTypes.h"

namespace bedrock {

// === Function-pointer typedefs for every MCBE method DynamicLight touches ===
using fn_LocalPlayer_tickWorld          = void  (*)(LocalPlayer*, Tick const&);
using fn_Actor_getPosition              = Vec3 const& (*)(Actor const*);
using fn_Player_getInventory            = Inventory& (*)(Player*);
using fn_Player_getSelectedItemSlot     = int   (*)(Player const*);
using fn_Player_getOffhandSlot          = ItemStack const& (*)(Player const*);
using fn_Player_getArmor                = ItemStack const& (*)(Actor const*, ArmorSlot);
using fn_Inventory_getItem              = ItemStack const& (*)(Inventory const*, int);
using fn_Actor_getDimension             = Dimension& (*)(Actor const*);
using fn_Actor_getLevel                 = Level& (*)(Actor const*);
using fn_Actor_getDimensionBlockSource  = BlockSource const& (*)(Actor const*);
using fn_Level_getBlockTypeRegistry     = BlockTypeRegistry* (*)(ILevel*);
using fn_BlockTypeRegistry_getDefault   = Block const& (*)(BlockTypeRegistry const*, HashedString const&, bool);
using fn_ItemStack_isNull               = bool (*)(ItemStack const*);
using fn_ItemStack_isBlock              = bool (*)(ItemStack const*);
using fn_ItemStack_getBlockForRender    = Block const* (*)(ItemStack const*);
using fn_ItemStack_getItem              = Item const* (*)(ItemStack const*);
using fn_Block_getTypeName              = std::string const& (*)(Block const*);
using fn_Block_getLightEmission         = uchar (*)(Block const*);
using fn_Item_getFullName               = std::string const& (*)(Item const*);
using fn_BlockSource_getChunkAt         = LevelChunk* (*)(BlockSource const*, BlockPos const&);
using fn_BlockSource_getBlock           = Block const& (*)(BlockSource const*, BlockPos const&);
using fn_BlockSource_getMinHeight       = int (*)(BlockSource const*);
using fn_Dimension_getBlockSourceMain   = BlockSource& (*)(Dimension*);
using fn_LevelChunk_lightingCallbacks   = void (*)(LevelChunk*, ChunkBlockPos const&, Block const&, Block const&, BlockSource*);
using fn_LevelChunk_isReadOnly          = bool (*)(LevelChunk const*);
using fn_HashedString_ctor              = void (*)(HashedString*, char const*);
using fn_HashedString_dtor              = void (*)(HashedString*);

struct Symbols {
    void* libHandle = nullptr;

    fn_LocalPlayer_tickWorld         LocalPlayer_tickWorld         = nullptr;
    fn_Actor_getPosition             Actor_getPosition             = nullptr;
    fn_Player_getInventory           Player_getInventory           = nullptr;
    fn_Player_getSelectedItemSlot    Player_getSelectedItemSlot    = nullptr;
    fn_Player_getOffhandSlot         Player_getOffhandSlot         = nullptr;
    fn_Player_getArmor               Player_getArmor               = nullptr;
    fn_Inventory_getItem             Inventory_getItem             = nullptr;
    fn_Actor_getDimension            Actor_getDimension            = nullptr;
    fn_Actor_getLevel                Actor_getLevel                = nullptr;
    fn_Actor_getDimensionBlockSource Actor_getDimensionBlockSource = nullptr;
    fn_Level_getBlockTypeRegistry    Level_getBlockTypeRegistry    = nullptr;
    fn_BlockTypeRegistry_getDefault  BlockTypeRegistry_getDefault  = nullptr;
    fn_ItemStack_isNull              ItemStack_isNull              = nullptr;
    fn_ItemStack_isBlock             ItemStack_isBlock             = nullptr;
    fn_ItemStack_getBlockForRender   ItemStack_getBlockForRender   = nullptr;
    fn_ItemStack_getItem             ItemStack_getItem             = nullptr;
    fn_Block_getTypeName             Block_getTypeName             = nullptr;
    fn_Block_getLightEmission        Block_getLightEmission        = nullptr;
    fn_Item_getFullName              Item_getFullName              = nullptr;
    fn_BlockSource_getChunkAt        BlockSource_getChunkAt        = nullptr;
    fn_BlockSource_getBlock          BlockSource_getBlock          = nullptr;
    fn_BlockSource_getMinHeight     BlockSource_getMinHeight       = nullptr;
    fn_Dimension_getBlockSourceMain  Dimension_getBlockSourceMain  = nullptr;
    fn_LevelChunk_lightingCallbacks  LevelChunk_lightingCallbacks  = nullptr;
    fn_LevelChunk_isReadOnly         LevelChunk_isReadOnly         = nullptr;
    fn_HashedString_ctor             HashedString_ctor             = nullptr;
    fn_HashedString_dtor             HashedString_dtor             = nullptr;

    bool ok() const noexcept;
};

extern Symbols g_syms;

bool resolveAll();
void unloadLib();

// Helper: build a temporary HashedString on the stack.
class ScopedHashedString {
public:
    explicit ScopedHashedString(char const* s);
    ~ScopedHashedString();
    HashedString*       get()       { return reinterpret_cast<HashedString*>(buf); }
    HashedString const& ref() const { return *reinterpret_cast<HashedString const*>(buf); }
private:
    alignas(8) unsigned char buf[64]{}; // HashedString is ~48 bytes on arm64; 64 is safe.
};

} // namespace bedrock
