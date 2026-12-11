/*
cartotype_legend.h
Copyright (C) 2015-2025 CartoType Ltd.
See www.cartotype.com for more information.
*/

#pragma once

#include <cartotype_graphics_context.h>
#include <cartotype_framework_observer.h>
#include <vector>
#include <memory>

namespace CartoTypeCore
{

class LegendObjectParam;
class Framework;
class ThreadSafeNavigationState;

/**
The Legend class creates bitmaps showing sample map objects, with optional text lines and a scale,
to be used as a map legend or for visualisation in the style sheet editor.

Dimensions are specified with units, which may be "pt" (point), "pc" (pica), "cm" (centimetre),
"mm" (millimetre), "in" (inch), or "px" (pixel). An empty or unrecognised unit is taken as "px".

It's relatively expensive to construct a Legend object, so it is best to keep such an object in
existence rather than creating one as a temporary object in a draw loop.
*/
class Legend: public MFrameworkObserver
    {
    public:
    static std::unique_ptr<Legend> New(Result& aError,Framework& aFramework,uint32_t aStyle = KEmptyStyle);
    static std::unique_ptr<Legend> Copy(Result& aError,const Legend& aOther);
    ~Legend();

    /** A style flag used in the constructor to add the name of the main map as a title. */
    static constexpr uint32_t KStyleFlagTitle = 1;
    /** A style flag used in the constructor to add the scale in the form 1:NNN to the title. */
    static constexpr uint32_t KStyleFlagScaleInTitle = 2;
    /** A style flag used in the constructor to add lines for common map objects including roads, forests, parks and stations. */
    static constexpr uint32_t KStyleFlagMapObjects = 4;
    /** A style flag used in the constructor to add a scale bar. */
    static constexpr uint32_t KStyleFlagScaleBar = 8;
    /** A style flag used in the constructor to add a height profile for the current route. */
    static constexpr uint32_t KStyleFlagHeightProfile = 16;
    /** A style flag used in the constructor to use the style for turn instructions; the instructions themselves are not added. */
    static constexpr uint32_t KStyleFlagTurnStyle = 32;
    /** A style flag used in the constructor to use the style for a scale bar; the scale bar itself is not added. */
    static constexpr uint32_t KStyleFlagScaleStyle = 64;
    /** Style flags used in the constructor to select the standard style. */
    static constexpr uint32_t KStandardStyle = KStyleFlagTitle | KStyleFlagScaleInTitle | KStyleFlagMapObjects | KStyleFlagScaleBar;
    /**
    Style flags used in the constructor to create an empty legend object suitable for turn instructions.
    The font, border, colors, etc., of the legend can then be changed, after which the legend can be used in SetTurnInstructions.
    */
    static constexpr uint32_t KTurnStyle = KStyleFlagTurnStyle;
    /**
    Style flags used in the constructor to create an empty legend object suitable for a scale bar.
    The font, border, colors, etc., of the legend can then be changed, after which the legend can be used in SetScaleBar.
    */
    static constexpr uint32_t KScaleStyle = KStyleFlagScaleStyle;
    /** Style flags used in the constructor to create an empty legend object. */
    static constexpr uint32_t KEmptyStyle = 0;
    
    std::unique_ptr<Bitmap> CreateBitmap(Result& aError,double aWidth,const char* aUnit,const Point& aTopLeft,uint32_t aScaleDenominator = 0);
    void Clear();
    int32_t Pixels(double aDimension,const char* aUnit);

    void AddMapObjectLine(MapObjectType aType,const String& aLayer,FeatureInfo aFeatureInfo,const String& aStringAttrib,const String& aLabel);
    void AddTextLine(const String& aText);
    void AddScaleLine();
    void AddTurnLine(bool aAbbreviate);
    void AddHeightProfileLine();

    void SetMainStyleSheet(const char* aData,size_t aLength);
    void SetExtraStyleSheet(const char* aData,size_t aLength);
    void SetBackgroundColor(Color aColor);
    void SetBorder(Color aColor,double aStrokeWidth,double aRadius,const char* aUnit);
    void SetMarginWidth(double aMarginWidth,const char* aUnit);
    void SetMinLineHeight(double aLineHeight,const char* aUnit);
    void SetLabelWrapWidth(double aWrapWidth,const char* aUnit);
    void SetFontFamily(const String& aFontFamily);
    void SetFontStyle(uint32_t aFontStyle);
    void SetFontSize(double aFontSize,const char* aUnit);
    void SetTextColor(Color aTextColor);
    void SetDiagramColor(Color aColor);
    Color DiagramColor() const;
    void SetAlignment(Align aAlignment);
    void SetPolygonRotation(double aDegrees);
    bool UsesRoute() const;
    void SetTurnInstruction(const MString& aText);
    String TurnInstruction();
    uint32_t Serial() const;
    std::shared_ptr<ThreadSafeNavigationState> NavigationState() const;
    void SetNavigationState(std::shared_ptr<ThreadSafeNavigationState> aState);
    bool HasScale() const;

    private:
    Legend(Framework& aFramework,uint32_t aStyle = KEmptyStyle);
    Legend(const Legend& aOther);

    std::unique_ptr<Bitmap> CreateBitmapInternal(double aWidth,const char* aUnit,const Point& aTopLeft,uint32_t aScaleDenominator = 0);
    void Populate(uint32_t aStyle,const MString& aDataSetName);
    bool DrawScale(GraphicsContext& aGc,const LegendObjectParam& aParam,int32_t aX,int32_t aY,int32_t aWidth,Color aBlendColor,const Point& aTopLeft);
    bool DrawHeightProfile(GraphicsContext& aGc,const LegendObjectParam& aParam,int32_t aX,int32_t aY,int32_t aWidth,Color aBlendColor);
    void Copy(const Legend& aOther);
    void UpdateRouteColor();
    void UpdateHeightProfile();

    // virtual functions from MFrameworkObserver, which inherits MNavigatorObserver
    void OnLocaleChange(const char* aNewLocale) override;
    void OnRoute(std::shared_ptr<Route> aRoute) override;
    void OnTurn(const NavigatorTurn& aFirstTurn,const NavigatorTurn* aSecondTurn,const NavigatorTurn* aContinuationTurn,double aDistanceLeft,double aTimeLeft) override;
    void OnState(CartoTypeCore::NavigationState aState) override;
    void OnStyleChange() override;

    std::unique_ptr<Framework> m_framework;
    std::weak_ptr<CMap> m_source_map; // the map on which the legend is to be overlaid: provides the scale and the blend style sheet; a weak ptr to avoid circular reference via CMap->CNoticeManager->Legend->CMap
    std::vector<LegendObjectParam> m_object_array;
    std::shared_ptr<ThreadSafeNavigationState> m_navigation_state;
    std::vector<HeightProfilePoint> m_height_profile;
    uint32_t m_route_serial = 0;

    Color m_background_color { KWhite };
    Color m_border_color { KGray };
    int32_t m_border_width_in_pixels { };
    int32_t m_border_radius_in_pixels { };
    int32_t m_margin_width_in_pixels { };
    int32_t m_min_line_height_in_pixels { };
    int32_t m_label_wrap_width_in_pixels { };
    FontSpec m_font_spec;
    Color m_color { KGrey };
    Color m_diagram_color { KDarkGrey };
    Color m_route_color { KDarkGrey };
    Align m_alignment = Align::Left;
    double m_polygon_rotation { 0 };
    double m_metre { };
    double m_pt { };
    double m_inch { };
    bool m_has_scale = false;
    bool m_has_turn = false;
    bool m_has_height_profile = false;
    };

}
