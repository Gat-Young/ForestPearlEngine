#pragma once
#include <filesystem>
#include <string>
#include <string_view>

class FPPathManager
{
public:
    static FPPathManager& Get()
    {
        static FPPathManager Instance;
        return Instance;
    }

    void Initialize(std::string_view ProjectName);

    std::string GetAssetPath(const std::string& RelativePath) const;

    std::string GetAssetRoot() const;
    
    std::string GetEngineAssetPath(const std::string& RelativePath) const;

    std::string GetEngineAssetRoot() const;

    std::string GetEngineAssetShaderPath(const std::string& RelativePath) const;

    std::string GetAssetShaderPath(const std::string& RelativePath) const;

    std::string GetProjectName();

    std::wstring StringToWString(const std::string& String);

private:
    FPPathManager() = default;

    // 디버거/프로파일러마다 프로세스의 작업 디렉터리를 다르게 잡는 경우가 있어서
    // (예: $(ProjectDir)), CWD 기준 상대경로 대신 exe가 실제로 위치한 폴더를 기준으로 삼는다
    static std::filesystem::path GetExecutableDirectory();

private:
    std::filesystem::path AssetRoot;
    std::filesystem::path EngineAssetRoot;
    std::string ProjectName;
};