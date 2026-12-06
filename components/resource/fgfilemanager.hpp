/*
  Copyright (C) 2019, 2020 cc9cii

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.

  cc9cii cc9c@iinet.net.au

  This version was altered from the original source for OpenMW and OSG.
*/                                                                                                                     \
#ifndef OPENMW_COMPONENTS_RESOURCE_FGFILEMANAGER_H
#define OPENMW_COMPONENTS_RESOURCE_FGFILEMANAGER_H

#include <memory>
#include <variant>

#include <components/fg/ctl.hpp>
#include <components/fg/egm.hpp>
#include <components/fg/egt.hpp>
#include <components/vfs/pathutil.hpp>

#include "resourcemanager.hpp"

namespace Resource
{
    using FgFile = std::variant<Fg::Egm, Fg::Egt, Fg::Ctl>;

    /// @note May be used from any thread.
    class FgFileManager : public ResourceManager<std::shared_ptr<const FgFile>>
    {
    public:
        FgFileManager(const VFS::Manager* vfs, double expiryDelay);
        ~FgFileManager() = default;

        std::shared_ptr<const Fg::Egm> getEgm(VFS::Path::NormalizedView mesh);
        std::shared_ptr<const Fg::Egt> getEgt(VFS::Path::NormalizedView mesh);
        std::shared_ptr<const Fg::Ctl> getCtl(VFS::Path::NormalizedView path);

        void reportStats(unsigned int frameNumber, osg::Stats* stats) const override;

    private:
        template <class T, auto read>
        std::shared_ptr<const T> get(VFS::Path::NormalizedView mesh, VFS::Path::ExtensionView extension);
    };
}

#endif
