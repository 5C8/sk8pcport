// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ROPA::Manager: the ROPA effects registered by id, and the ROPA console variables.
#ifndef ROPA_ROPAMANAGER_H
#define ROPA_ROPAMANAGER_H
#pragma once
#include "Effect.h"
#include "EASTL/vector_map.h"
#include "scaffold/core/confman/consolevar.h"
static cVarBoolRef cv_EnableRopa("ROPA_Core", "cv_EnableRopa", "Enable ROPA", true, NULL);
static cVarIntRef cv_NbWipeOutFrames("ROPA_Tuning", "cv_NbWipeOutFrames", "Nb WipeOut frames", 8, 1, 20, NULL);
namespace ROPA {
/// The registry of the loaded ROPA effects by id; it owns them. Laid out so the asserts sit
/// on the lines the binary passes.
class Manager
{
public:
    ~Manager() { XCORE_ASSERT_MSG(mEffects.size() == 0, "ROPAManager: deleting a ROPAManager that still has effects registered\n"); }

    /// Registers effect under id. Registering an id twice asserts; the new effect then replaces
    /// (and deletes) the one registered before, unless it is the same.
    void RegisterEffect(Effect *effect, unsigned __int64 id)
    {
        EffectMapIterator it = mEffects.find(id);
        if (it == mEffects.end())
        {
            mEffects[id] = effect;
        }
        else
        {
            XCORE_ASSERT_MSG(false, "ROPAManager: trying to register an effect twice\n");
            if (it->second != effect)
            {
                delete it->second;
                it->second = effect;
            }
        }
    }

    void UnRegisterEffect(Effect *);

    Effect *GetEffect(unsigned __int64);

    /// Deletes every registered effect and empties the registry.
    void DeleteAll()
    {
        EffectMapIterator itEnd = mEffects.end();
        for (EffectMapIterator it = mEffects.begin(); it != itEnd; ++it)
            delete it->second;

        mEffects.clear();
    }

private:
    typedef eastl::vector_map<unsigned __int64,Effect *,eastl::less<unsigned __int64>,eastl::allocator,eastl::vector<eastl::pair<unsigned __int64,Effect *>,eastl::allocator> > EffectMap;
    typedef eastl::pair<unsigned __int64,Effect *> *EffectMapIterator;
    eastl::vector_map<unsigned __int64,Effect *,eastl::less<unsigned __int64>,eastl::allocator,eastl::vector<eastl::pair<unsigned __int64,Effect *>,eastl::allocator> > mEffects;
};

} // namespace ROPA

#endif // ROPA_ROPAMANAGER_H
