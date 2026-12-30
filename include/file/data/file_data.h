#pragma once

#include <file/file_error.h>
#include <file/stream/base_file.h>

namespace fm
{
    // Base commune à tous les formats. Ce qu'un fichier sait fournir (image, commentaires...)
    // est décrit par les interfaces de file/data/, à récupérer avec As<Interface>().
    class FileData
    {
    protected:
        BaseFile* mp_file = nullptr; // non possédé : doit rester ouvert pendant Init()

        FileData() = default;

        virtual EFileError Extract() = 0;

    public:
        virtual ~FileData() = default;

        // Non copiable : les interfaces donnent des pointeurs vers les données stockées ici
        FileData(const FileData&) = delete;

        FileData& operator=(const FileData&) = delete;

        EFileError Init(BaseFile* file);
        void Uninit();

        // nullptr si le format n'implémente pas l'interface demandée
        template <typename Interface>
        [[nodiscard]] Interface* As()
        {
            return dynamic_cast<Interface*>(this);
        }

        template <typename Interface>
        [[nodiscard]] const Interface* As() const
        {
            return dynamic_cast<const Interface*>(this);
        }
    };
} // namespace fm
