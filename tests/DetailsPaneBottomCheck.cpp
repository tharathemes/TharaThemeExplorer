#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <windows.h>
#include "DetailsPaneBottom.h"

int main()
{
    using namespace TharaNav;

    WORD id = 0;
    assert(DetailsPaneBottom::IsFolderLayoutId(MAKEINTRESOURCEW(3), L"UIFILE", id) && id == 3);
    assert(DetailsPaneBottom::IsFolderLayoutId(MAKEINTRESOURCEW(4), L"uifile", id) && id == 4);
    assert(DetailsPaneBottom::IsFolderLayoutId(MAKEINTRESOURCEW(5), L"UIFILE", id) && id == 5);
    assert(DetailsPaneBottom::IsFolderLayoutId(MAKEINTRESOURCEW(6), L"UIFILE", id) && id == 6);
    assert(DetailsPaneBottom::IsFolderLayoutId(MAKEINTRESOURCEW(19), L"UIFILE", id) && id == 19);
    assert(DetailsPaneBottom::IsFolderLayoutId(MAKEINTRESOURCEW(20), L"UIFILE", id) && id == 20);
    assert(DetailsPaneBottom::IsFolderLayoutId(MAKEINTRESOURCEW(21), L"UIFILE", id) && id == 21);

    assert(!DetailsPaneBottom::IsFolderLayoutId(MAKEINTRESOURCEW(15), L"UIFILE", id));
    assert(!DetailsPaneBottom::IsFolderLayoutId(MAKEINTRESOURCEW(23), L"UIFILE", id));
    assert(!DetailsPaneBottom::IsFolderLayoutId(MAKEINTRESOURCEW(35), L"UIFILE", id));
    assert(!DetailsPaneBottom::IsFolderLayoutId(MAKEINTRESOURCEW(3), MAKEINTRESOURCEW(2), id));
    assert(!DetailsPaneBottom::IsFolderLayoutId(L"NamedLayout", L"UIFILE", id));

    const char *sampleXml =
        "<duixml>\r\n"
        "<Element resid=\"FolderLayout\" layout=\"borderlayout()\">\r\n"
        "<Element id=\"atom(Window)\" layoutpos=\"client\" layout=\"borderlayout()\">\r\n"
        "<StatusBarModule ModuleID=\"StatusBarModule\" layoutpos=\"bottom\" layout=\"filllayout()\"/>\r\n"
        "<Element id=\"atom(ViewHostContainer)\" layoutpos=\"client\" layout=\"borderlayout()\">\r\n"
        "<ProperTreeModule ModuleID=\"ProperTreeModule\" layoutpos=\"left\"/>\r\n"
        "<DetailsContainer layoutpos=\"right\"/>\r\n"
        "<ViewHost id=\"atom(clientviewhost)\" layoutpos=\"client\"/>\r\n"
        "</Element>\r\n"
        "</Element>\r\n"
        "</Element>\r\n"
        "</duixml>\r\n";

    std::string transformed;
    assert(DetailsPaneBottom::TransformFolderLayoutXml(sampleXml, std::strlen(sampleXml), transformed));
    assert(transformed.find("<DetailsContainer layoutpos=\"right\"/>") == std::string::npos);
    assert(transformed.find("id=\"atom(PreviewContainer)\" height=\"90rp\" layoutpos=\"bottom\"") != std::string::npos);
    assert(transformed.find("ModuleID=\"PreviewThumbnailModule\"") != std::string::npos);
    assert(transformed.find("ModuleID=\"PreviewMetadataModule\"") != std::string::npos);
    assert(transformed.find("id=\"atom(PreviewPaneSizer)\"") != std::string::npos);
    assert(transformed.find("id=\"atom(ReadingPane)\"") != std::string::npos);
    assert(transformed.find("id=\"atom(ReadingPaneSizer)\"") != std::string::npos);

    const size_t statusPos = transformed.find("<StatusBarModule");
    const size_t previewPos = transformed.find("id=\"atom(PreviewContainer)\"");
    const size_t readingPos = transformed.find("id=\"atom(ReadingPane)\"");
    assert(statusPos != std::string::npos && previewPos != std::string::npos && readingPos != std::string::npos);
    assert(statusPos < previewPos && previewPos < readingPos);

    // Second pass must cleanly decline because PreviewContainer already exists.
    std::string secondPass;
    assert(!DetailsPaneBottom::TransformFolderLayoutXml(transformed.c_str(), transformed.size(), secondPass));

    // Unexpected XML without FolderLayout / DetailsContainer must return false.
    const char *nonFolder = "<duixml><Element resid=\"Other\"/><StatusBarModule/></duixml>";
    assert(!DetailsPaneBottom::TransformFolderLayoutXml(nonFolder, std::strlen(nonFolder), secondPass));

    puts("PASS DetailsPaneBottom transforms FolderLayout UIFILE XML cleanly and declines non-matching XML");
    return 0;
}
