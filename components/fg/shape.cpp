/*
  Copyright (C) 2020 cc9cii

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

  Based on the cryptic notes on https://facegen.com/dl/sdk/doc/manual/indepth.html
  and https://facegen.com/dl/sdk/doc/manual/fileformats.html.

*/
#include "fgsam.hpp"

#include <iostream> // FIXME: for debugging only
#include <stdexcept>

#include <boost/algorithm/string.hpp>

#include <OgreCommon.h> // Ogre::Box
#include <OgreHardwarePixelBuffer.h>
#include <OgrePixelFormat.h>
#include <OgreTextureManager.h> // FIXME: for debugging only

#include <components/misc/rng.hpp> // FIXME: temp while playing with happy/sad/etc

#include "fgctl.hpp"
#include "fgegm.hpp"
#include "fgegt.hpp"
#include "fgfile.hpp"
#include "fgtri.hpp"

namespace FgLib
{
    std::vector<float> FgSam::mDefaultNpcSymCoeff = [] {
        std::vector<float> v;
        v.resize(50, 1.f);
        // return std::move(v);
        return v;
    }();

    std::vector<float> FgSam::mDefaultNpcAsymCoeff = [] {
        std::vector<float> v;
        v.resize(30, 1.f);
        // return std::move(v);
        return v;
    }();

    bool FgSam::buildMorphedVertices(std::vector<Ogre::Vector3>& fgMorphVertices,
        const std::vector<Ogre::Vector3>& fgVertices, const std::string& nif, const std::vector<float>& raceSymCoeff,
        const std::vector<float>& raceAsymCoeff, const std::vector<float>& npcSymCoeff,
        const std::vector<float>& npcAsymCoeff) const
    {
        FgFile<FgEgm> egmFile;
        const FgEgm* egm = egmFile.getOrLoadByMeshName(nif);

        if (egm == nullptr)
            return false; // not possible to recover

        FgFile<FgTri> triFile;
        const FgTri* tri = triFile.getOrLoadByMeshName(nif);

        if (tri == nullptr)
            return false; // not possible to recover

        if (tri->needsNifVertices()) // TRI doesn't exist, so nothing populated
        {
            std::string name = nif;
            boost::algorithm::to_lower(name);
            size_t pos = name.find_last_of(".");
            if (pos != std::string::npos && name.substr(pos + 1) == "nif")
                name = name.substr(0, pos + 1) + "tri";

            // use the supplied fgVertices to create a dummy TRI file then store it
#if defined(__GNUC__) && __GNUC__ < 8
            tri = triFile.replaceFile(name, std::unique_ptr<FgTri>(new FgTri(fgVertices)));
#else
            tri = triFile.replaceFile(name, std::make_unique<FgTri>(fgVertices));
#endif
        }

        return buildMorphedVerticesImpl(
            fgMorphVertices, egm, tri, raceSymCoeff, raceAsymCoeff, npcSymCoeff, npcAsymCoeff);
    }

    // variant for Hat/NoHat hair
    bool FgSam::buildMorphedVertices(std::vector<Ogre::Vector3>& fgMorphVertices,
        const std::vector<Ogre::Vector3>& fgVertices, const std::string& nif, const std::vector<float>& raceSymCoeff,
        const std::vector<float>& raceAsymCoeff, const std::vector<float>& npcSymCoeff,
        const std::vector<float>& npcAsymCoeff, bool hat) const
    {
        FgFile<FgTri> triFile;
        const FgTri* tri = triFile.getOrLoadByMeshName(nif);

        if (tri == nullptr)
            return false; // not possible to recover

        std::string name = nif;
        boost::algorithm::to_lower(name);
        size_t pos = nif.find_last_of(".");
        if (pos == std::string::npos || nif.substr(pos + 1) != "nif")
            return false;

        if (tri->needsNifVertices())
        {
            name = nif.substr(0, pos + 1) + "tri";
#if defined(__GNUC__) && __GNUC__ < 8
            tri = triFile.replaceFile(
                boost::algorithm::to_lower_copy(name), std::unique_ptr<FgTri>(new FgTri(fgVertices)));
#else
            tri = triFile.replaceFile(boost::algorithm::to_lower_copy(name), std::make_unique<FgTri>(fgVertices));
#endif
        }

        FgFile<FgEgm> egmFile;
        const FgEgm* egm = egmFile.getOrLoadByName(nif.substr(0, pos) + (hat ? "hat.egm" : "nohat.egm"));

        if (egm == nullptr)
            return false; // not possible to recover

        return buildMorphedVerticesImpl(
            fgMorphVertices, egm, tri, raceSymCoeff, raceAsymCoeff, npcSymCoeff, npcAsymCoeff);
    }

    bool FgSam::buildMorphedVerticesImpl(std::vector<Ogre::Vector3>& fgMorphVertices, const FgEgm* egm,
        const FgTri* tri, const std::vector<float>& raceSymCoeff, const std::vector<float>& raceAsymCoeff,
        const std::vector<float>& npcSymCoeff, const std::vector<float>& npcAsymCoeff) const
    {
        // NOTE: Not sure what to do with "Stat Morph Vertices". (see TRI in "fileformats")
        //       For headhuman.nif, the number of vertices are 0x4FB, which equals tri.numVertices(),
        //       and the number of morph vertices are 0x1CD.
        //       (these are most likely used for poses such as lip sync and facial expressions)
        std::size_t numVertices = tri->numVertices();
        std::size_t numStatMorphVertices = tri->numStatMorphVertices();

        // TODO: maybe just return false rather than throw?
        if (egm->numVertices() != (numVertices + numStatMorphVertices))
        {
            throw std::runtime_error("SAM: Number of EGM vertices does not match that of TRI");
        }

        fgMorphVertices.resize(numVertices);

        const boost::scoped_array<float>& symMorphModeScales = egm->symMorphModeScales();
        const boost::scoped_array<float>& asymMorphModeScales = egm->asymMorphModeScales();
        const boost::scoped_array<std::int16_t>& symMorphModes = egm->symMorphModes();
        const boost::scoped_array<std::int16_t>& asymMorphModes = egm->asymMorphModes();

        const boost::scoped_array<float>& vertices = tri->vertices();

        // e.g. FO3 [ESM4::Npc] = {mFormId=0x00045ab7 mFlags=0x00040000 mEditorId="BarnScavenger" ...}
        //      usually just outside the door from COC "zBethOffice01"
        const std::vector<float>& npcSymCoeffRef = (npcSymCoeff.empty() ? mDefaultNpcSymCoeff : npcSymCoeff);
        const std::vector<float>& npcAsymCoeffRef = (npcAsymCoeff.empty() ? mDefaultNpcAsymCoeff : npcAsymCoeff);

        std::size_t index;
        float coeff, scale, xMorph, yMorph, zMorph;
        for (std::size_t i = 0; i < numVertices; ++i)
        {
            xMorph = yMorph = zMorph = 0.f;
            for (std::size_t j = 0; j < 50; ++j) // for TES4 always 50 sym modes
            {
                // NOTE: just guessed that the race and npc coefficients should be added
                //       (see Thoronir-without-race-coeff.png, looks bad without the race coefficients)
                coeff = raceSymCoeff[j] + npcSymCoeffRef[j];
                scale = symMorphModeScales[j];
                // source has all the vertices for a given mode in a group
                index = 3 * ((numVertices + numStatMorphVertices) * j + i);

                xMorph += coeff * scale * symMorphModes[index + 0];
                yMorph += coeff * scale * symMorphModes[index + 1];
                zMorph += coeff * scale * symMorphModes[index + 2];
            }

            for (std::size_t k = 0; k < 30; ++k) // for TES4 always 30 asym modes
            {
                // WARN: coeff, scale and index reused
                coeff = raceAsymCoeff[k] + npcAsymCoeffRef[k];
                scale = asymMorphModeScales[k];
                index = 3 * ((numVertices + numStatMorphVertices) * k + i);

                xMorph += coeff * scale * asymMorphModes[index + 0];
                yMorph += coeff * scale * asymMorphModes[index + 1];
                zMorph += coeff * scale * asymMorphModes[index + 2];
            }

            index = 3 * i; // WARN: index reused
            fgMorphVertices[i].x = vertices[index + 0] + xMorph;
            fgMorphVertices[i].y = vertices[index + 1] + yMorph;
            fgMorphVertices[i].z = vertices[index + 2] + zMorph;
        }

        // FIXME: update normals, tangents and bitangents?

        return true;
    }

    // derive the age of the NPC
    float FgSam::getAge(const std::vector<float>& raceSymCoeff, const std::vector<float>& npcSymCoeff) const
    {
        FgFile<FgCtl> ctlFile;
        const FgCtl* ctl = ctlFile.getOrLoadByName("facegen\\si.ctl"); // WARN: hard-coded path
        const std::vector<std::pair<std::vector<float>, float>>& allPrtOffsetLinearControls = ctl->allPrtOffsetCtl();

        float coeff, scale;
        float age = 0.f;
        for (std::size_t j = 0; j < 50; ++j)
        {
            coeff = raceSymCoeff[j] + npcSymCoeff[j];
            scale = allPrtOffsetLinearControls[0 /*age GS*/].first[j];

            age += coeff * scale;
        }

        return age + allPrtOffsetLinearControls[0 /*age GS*/].second;
    }

    std::string FgSam::getTES4NpcDetailTexture_0(const std::string& npcFormIdString) const
    {
        // FIXME: need to be able to check other than oblivion.esm - can this hard-coded path change?
        std::string textureFile = "textures\\faces\\oblivion.esm\\" + npcFormIdString + "_0.dds";
        if (Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(textureFile))
            return textureFile;

        // mName = "textures\\faces\\oblivion.esm\\0001A117_0.dds"
        // SEBelmyneDreleth does not have a facegen texture
        //
        // there are others:
        //
        // mEditorId = "SESfara"          mFormId = 0x0001a116
        // mEditorId = "SE01GaiusPrentus" mFormId = 0x000133be
        return "";
    }

    std::string FgSam::getFO3NpcDetailTexture_0(const std::string& npcFormIdString) const
    {
        std::string textureFile = "textures\\characters\\facemods\\fallout3.esm\\" + npcFormIdString + "_0.dds";
        if (Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(textureFile))
            return textureFile;

        return "";
    }

    std::string FgSam::getFONVNpcDetailTexture_0(const std::string& npcFormIdString) const
    {
        std::string textureFile = "textures\\characters\\facemods\\falloutnv.esm\\" + npcFormIdString + "_0.dds";
        if (Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(textureFile))
            return textureFile;

        return "";
    }

    std::string FgSam::getTES5NpcDetailTexture_0(const std::string& npcFormIdString) const
    {
        std::string textureFile = "textures\\actors\\facemods\\skyrim.esm\\" + npcFormIdString + "0.dds";
        if (Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(textureFile))
            return textureFile;

        return "";
    }

    bool FgSam::getMorphedTES4BodyTexture(Ogre::TexturePtr& morphTexture, const std::string& mesh,
        const std::string& texture, const std::string& npcName, const std::vector<float>& raceSymCoeff,
        const std::vector<float>& npcSymCoeff) const
    {
        std::string meshName = boost::to_lower_copy(mesh);
        // bool isFemale = meshName.find("female") != std::string::npos;

        // femaleupperbody.nif -> upperbodyhumanfemale.egt
        // femalelowerbody.nif -> body.egt
        // upperbody.nif       -> upperbodyhumanmale.egt
        // lowerbody.nif       -> body.egt
        std::size_t pos = mesh.find_last_of(".");
        if (pos == std::string::npos)
            return false; // should throw?

        if (meshName.find("femaleupperbody") != std::string::npos)
            meshName = mesh.substr(0, pos - 15) + "upperbodyhumanfemale.nif";
        else if (meshName.find("femalelowerbody") != std::string::npos)
            meshName = mesh.substr(0, pos - 15) + "body.nif";
        else if (meshName.find("upperbody") != std::string::npos)
            meshName = mesh.substr(0, pos - 9) + "upperbodyhumanmale.nif";
        else if (meshName.find("lowerbody") != std::string::npos)
            meshName = mesh.substr(0, pos - 9) + "body.nif";
        else
            return false; // should throw?

        FgFile<FgEgt> egtFile;
        const FgEgt* egt = egtFile.getOrLoadByMeshName(meshName);

        if (egt == nullptr)
            return false; // texture morph not possible

        return getMorphedTexture(morphTexture, egt, texture, npcName, raceSymCoeff, npcSymCoeff);
    }
}
