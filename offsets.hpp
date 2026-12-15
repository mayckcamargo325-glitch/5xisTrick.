#pragma once
#include <cstdint>

namespace Offsets {

    // ===== CADEIA BASE — GameFacade -> MatchGame =====
    constexpr uintptr_t GameFacade              = 0xA72E4E0;
    constexpr uintptr_t GameFacade_StaticFields = 0xB8;
    constexpr uintptr_t GameFacade_CurrentMatch = 0x8;
    constexpr uintptr_t BaseGame_Match          = 0x90;
    constexpr uintptr_t Match_PlayerDict        = 0xC0;
    constexpr uintptr_t Match_LocalPlayer       = 0xD8;
    constexpr uintptr_t Match_MetaManager       = 0xB8;

    // ===== DICIONÁRIO =====
    constexpr uintptr_t Dict_Entries     = 0x18;
    constexpr uintptr_t Dict_Count       = 0x20;
    constexpr uintptr_t Dict_ArrayHeader = 0x20;
    constexpr uintptr_t Dict_EntryStride = 0x18;
    constexpr uintptr_t Dict_EntryValue  = 0x10;

    // ===== PLAYER =====
    constexpr uintptr_t Player_HP         = 0x70;
    constexpr uintptr_t Player_IsDead     = 0x7C;
    constexpr uintptr_t Player_Name       = 0x490;
    constexpr uintptr_t Player_IsBot      = 0x4A0;
    constexpr uintptr_t Player_Camera     = 0x690;
    constexpr uintptr_t Player_Avatar     = 0x770;
    constexpr uintptr_t Player_IsFiring   = 0x848;

    // ===== AVATAR / TIME =====
    constexpr uintptr_t Avatar_Uma        = 0x138;
    constexpr uintptr_t Uma_Visible       = 0x101;
    constexpr uintptr_t Uma_Data          = 0x28;
    constexpr uintptr_t UmaData_IsLocalTeam = 0x81;

    // ===== CAMERA =====
    constexpr uintptr_t Camera_Follow  = 0x30;
    constexpr uintptr_t Camera_IntPtr  = 0x10;
    constexpr uintptr_t Camera_Matrix  = 0x100;

    // ===== HP =====
    constexpr uintptr_t HP_List  = 0x10;
    constexpr uintptr_t HP_Entry = 0x20;
    constexpr uintptr_t HP_Value = 0x18;

    // ===== BONES =====
    constexpr uintptr_t Bone_Head          = 0x6A0;
    constexpr uintptr_t Bone_Hip           = 0x6A8;
    constexpr uintptr_t Bone_Breast        = 0x6B0;
    constexpr uintptr_t Bone_Root          = 0x6C8;
    constexpr uintptr_t Bone_LeftShoulder  = 0x708;
    constexpr uintptr_t Bone_RightShoulder = 0x710;
    constexpr uintptr_t Bone_LeftAnkle     = 0x6D8;
    constexpr uintptr_t Bone_RightAnkle    = 0x6E0;
    constexpr uintptr_t Bone_LeftToe       = 0x6E8;
    constexpr uintptr_t Bone_RightToe      = 0x6F0;
    constexpr uintptr_t Bone_LeftForeArm   = 0x730;
    constexpr uintptr_t Bone_RightForeArm  = 0x728;
    constexpr uintptr_t Bone_LeftHand      = 0x720;
    constexpr uintptr_t Bone_RightHand     = 0x718;

    // ===== LOOT =====
    constexpr uintptr_t MetaManager_DropObjects = 0x18;
    constexpr uintptr_t DropObject_Guid         = 0x20;
    constexpr uintptr_t DropObject_ResID        = 0x64;
    constexpr uintptr_t DropObject_Position     = 0x68;
    constexpr uintptr_t DropObject_Landed       = 0x9C;

    // ===== STRING =====
    constexpr uintptr_t String_Length = 0x10;
    constexpr uintptr_t String_Chars  = 0x14;
}
