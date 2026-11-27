// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAttribMaterialResolver: resolves scope parameters from attribute collections; cAttribMaterialKey's
/// shader lookup.

#include "materialman/attribmaterialresolver.h"
#include "materialman/materialkey.h"
#include "scope/scope.h"
#include "attribsys/runtime/attribsys.h"

/**
  \brief The attribute material resolver.
  \return The one instance, constructed on first use.
*/
// 0x8392EA20
cAttribMaterialResolver &cAttribMaterialResolver::Get()
{
    static cAttribMaterialResolver AttribMaterialResolver;
    return AttribMaterialResolver;
}

/**
  \brief Points every parameter of a scope that has an attribute of the same name in the instance's
         collection at that attribute's data.
  \param scope     Scope whose parameter blocks are resolved.
  \param instance  Attribute collection the data comes from.
*/
// 0x8392F088
void cAttribMaterialResolver::ResolveAttribData(Scope::cScope *scope, Attrib::Instance &instance)
{
    for (int blockIndex = 0; blockIndex < scope->GetNumBlocks(); ++blockIndex)
    {
        Scope::cParamBlock *block = scope->GetBlockByIndex(blockIndex);
        for (int paramIndex = 0; paramIndex < block->GetNumParams(); ++paramIndex)
        {
            Scope::cParam *param = block->GetParamByIndex(paramIndex);

            // The attribute key is the hash of the parameter's name.
            Attrib::Attribute a = instance.Get(Attrib::StringToKey(param->GetName().c_str()));
            void *data = const_cast<void *>(a.GetDataAddress());
            if (data != NULL)
                param->SetDataPtr(data);
        }
    }
}

/**
  \brief Resolves a scope from the attribute collection a material key names.
  \param scope  Scope whose parameters are resolved.
  \param MKey   Attribute material key: MKey[0] is the class key, MKey[1] the collection key.
*/
// 0x8392F240
void cAttribMaterialResolver::Resolve(Scope::cScope *scope, cMaterialKey &MKey)
{
    Attrib::RefSpec MaterialRefSpec(MKey[0], MKey[1]);
    Attrib::Instance MaterialInstance(MaterialRefSpec, 0);
    ResolveAttribData(scope, MaterialInstance);
}

/**
  \brief The shader of the material: the collection's "shader" attribute.
  \return The shader name.
*/
// 0x8392EAA0
const char *cAttribMaterialKey::GetShader()
{
    Attrib::RefSpec MaterialRefSpec(mKeys[0], mKeys[1]);
    Attrib::Instance MaterialInstance(MaterialRefSpec, 0);

    // Asserts unconditionally (the binary's expression is "0"), then reads the shader anyway.
#line 50
    XCORE_ASSERT(0);
    Attrib::Attribute a = MaterialInstance.Get(Attrib::StringToKey("shader"));
    return a.Get<const char *>(0);
}
