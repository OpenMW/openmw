#ifndef GAME_STATE_CHARACTERMANAGER_H
#define GAME_STATE_CHARACTERMANAGER_H

#include <filesystem>
#include <list>

#include "character.hpp"

namespace MWState
{
    class CharacterManager
    {
        std::filesystem::path mPath;

        // Uses std::list, so that mCurrent stays valid when characters are deleted
        std::list<Character> mCharacters;

        Character* mCurrent;
        std::string mGame;

        ToUTF8::Utf8Encoder* mEncoder;

    private:
        CharacterManager(const CharacterManager&);
        ///< Not implemented

        CharacterManager& operator=(const CharacterManager&);
        ///< Not implemented

        std::list<Character>::iterator findCharacter(const MWState::Character* character);

        std::filesystem::path buildCharacterPath(const std::string& name) const;
        ///< Converts a character name into a save directory filesystem path

    public:
        CharacterManager(
            std::filesystem::path saves, const std::vector<std::string>& contentFiles, ToUTF8::Utf8Encoder* encoder);

        Character* getCurrentCharacter();
        ///< @note May return null

        void deleteSlot(const MWState::Slot* slot, const Character*& character);

        Character* findCharacterByName(const std::string& name);
        ///< Return the character saved in the directory belonging to \a name
        /// \note May return null

        Character* createCharacter(const std::string& name);
        ///< Create new character within saved game management
        /// \param name Name for the character (does not need to be unique)

        void setCurrentCharacter(const Character* character);

        std::list<Character>::const_iterator begin() const;

        std::list<Character>::const_iterator end() const;
    };
}

#endif
