/*
cartotype_framework_base.h
Copyright (C) 2025 CartoType Ltd.
See www.cartotype.com for more information.
*/

#pragma once

#include <cartotype_base.h>
#include <cartotype_graphics_context.h>
#include <cartotype_map_object.h>

#include <unordered_map>
#include <string_view>

namespace CartoTypeCore
{

/** Types of task performed by the AI system. */
enum class AITaskType
    {
    /** Load an AI model from a file. */
    LoadModel,
    /** Unload the current AI model. */
    UnloadModel,
    /** Send a chat query. */
    Chat,
    /** Parse a free-form street address into structured form. */
    ParseAddress,
    /** Translate route guidance from English to another language.  */
    TranslateRouteGuidance,
    /** Open a field assistant database. */
    OpenFieldAssistant
    };

/** A field assistant asset, which is a named geographic location. */
class FieldAssistantAsset
    {
    public:
    /** The name of the asset. */
    std::string Name;
    /** The name of the asset, case-folded and with whitespace and accents stripped. */
    std::string FoldedName;
    /** The location of the asset in degrees latitude and longitude. */
    PointFP LocationDegrees;
    };

/** A field assistant reference, which is a document ID and page number. */
class FieldAssistantRef
    {
    public:
    /** The index of the document in the field assistant database. Valid indexes are positive. */
    int DocIndex = 0;
    /** The page number within the document. */
    int PageNumber = 0;
    };

/** A result returned by a field assistant query. */
class FieldAssistantResult
    {
    public:
    /** The answer to the query. */
    std::string Answer;
    /** Assets referred to in the query. */
    std::vector<FieldAssistantAsset> AssetArray;
    /** References used in the answer. */
    std::vector<FieldAssistantRef> RefArray;
    };

struct StringHash
    {
    using is_transparent = void; // enables heterogeneous lookup: we can use string_view as well as string to index a std::map or std::unordered_map
    size_t operator()(std::string_view txt) const
        {
        return std::hash<std::string_view>{}(txt);
        }
    size_t operator()(const std::string& txt) const
        {
        return std::hash<std::string>{}(txt);
        }
    };

/** A type for a map from strings to field asistant assets, indexable by strings and string views. */
using FieldAssistantAssetMap = std::unordered_map<std::string,FieldAssistantAsset,StringHash,std::equal_to<>>;

/** A function called by the asynchronous Find function. It provides the map objects found, if any. */
using FindAsyncCallBack = std::function<void(std::unique_ptr<MapObjectArray> aMapObjectArray)>;
/** A function called by the asynchronous Find function for map object group arrays. It provides the map object groups found, if any. */
using FindAsyncGroupCallBack = std::function<void(std::unique_ptr<MapObjectGroupArray> aMapObjectGroupArray)>;
/** A function called by the asynchronous LoadMap function. It provides the result of an attempted load, and the filename used. */
using LoadMapAsyncCallBack = std::function<void(Result aError,const String& aFileName,const std::string& aKey)>;
/** A function called by most asynchronous AI functions. It provides the result code, task type, and returned data as a string. */
using AIAsyncCallBack = std::function<void(Result aError,AITaskType aTaskType,const std::string& aData)>;
/** A function called by the asynchronous field assistant query function. It provides the result code and the returned data. */
using AskFieldAssistantAsyncCallBack = std::function<void(Result aError,const FieldAssistantResult& aResult)>;

/**
A range of map files (CTM1 files) representing tiles.
Used in TileParam.
*/
class TileSet
    {
    public:
    /**
    A std::format template used to create the filename, using integer arguments zoom, x, y in that order.
    The arguments may be reordered using argument indexes: see the std::format documentation for details.
    */
    std::string FileNameTemplate;
    /** The inclusive range of files that are available. */
    Rect TileRange;
    /** The zoom level of these tiles. */
    int FileZoom = 0;
    /** The minimum zoom level at which these tiles are to be drawn. */
    int MinDisplayZoom = KMinTileZoomLevel;
    /** The maximum zoom level at which these tiles are to be drawn. */
    int MaxDisplayZoom = KMaxTileZoomLevel;
    };

/** Parameters specifying map files (CTM1 files) representing tiles to be loaded and unloaded automatically. */
class TileParam
    {
    public:
    /** The file sets. */
    std::vector<TileSet> TileSetArray;
    };

/**
Information about a change to one or more of the map databases used by a Framework, which may have been loaded, unloaded, enabled or disabled, or,
in the case of writable maps, the map data may have been changed by insertions or deletions.
*/
class MapChange
    {
    public:
    /** True if the map has been loaded or unloaded. */
    bool LoadedOrUnloaded = false;
    /** True if the combined extent of all maps has changed. */
    bool CombinedExtentChanged = false;
    };

}
