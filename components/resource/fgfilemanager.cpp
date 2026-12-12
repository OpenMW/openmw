/*
  This file is a modified version of cc9cii's work, and includes changes made by others
  under OpenMW's license. The original copyright notice is preserved below.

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
*/
#include "fgfilemanager.hpp"

#include <exception>
#include <optional>

#include <components/debug/debuglog.hpp>
#include <components/vfs/manager.hpp>

#include "cachestats.hpp"
#include "objectcache.hpp"

namespace Resource
{
    FgFileManager::FgFileManager(const VFS::Manager* vfs, double expiryDelay)
        : ResourceManager(vfs, expiryDelay)
    {
    }

    template <class T, auto read>
    std::shared_ptr<const T> FgFileManager::get(VFS::Path::NormalizedView mesh, VFS::Path::ExtensionView extension)
    {
        VFS::Path::Normalized path(mesh);
        path.changeExtension(extension);
        std::optional<std::shared_ptr<const FgFile>> cached = mCache->getRefFromObjectCacheOrNone(path.value());
        if (!cached)
        {
            std::shared_ptr<const FgFile> file;
            if (mVFS->exists(path))
            {
                try
                {
                    file = std::make_shared<const FgFile>(read(mVFS->get(path)));
                }
                catch (const std::exception& e)
                {
                    Log(Debug::Error) << "Failed to load " << path << ": " << e.what();
                }
            }
            mCache->addEntryToObjectCache(path.value(), file);
            cached = std::move(file);
        }
        if (*cached == nullptr)
            return nullptr;
        return std::shared_ptr<const T>(*cached, &std::get<T>(**cached));
    }

    std::shared_ptr<const Fg::Egm> FgFileManager::getEgm(VFS::Path::NormalizedView mesh)
    {
        return get<Fg::Egm, Fg::readEgm>(mesh, VFS::Path::ExtensionView("egm"));
    }

    std::shared_ptr<const Fg::Egt> FgFileManager::getEgt(VFS::Path::NormalizedView mesh)
    {
        return get<Fg::Egt, Fg::readEgt>(mesh, VFS::Path::ExtensionView("egt"));
    }

    std::shared_ptr<const Fg::Ctl> FgFileManager::getCtl(VFS::Path::NormalizedView path)
    {
        return get<Fg::Ctl, Fg::readCtl>(path, VFS::Path::ExtensionView("ctl"));
    }

    void FgFileManager::reportStats(unsigned int frameNumber, osg::Stats* stats) const
    {
        Resource::reportStats("FaceGen", frameNumber, mCache->getStats(), *stats);
    }
}
