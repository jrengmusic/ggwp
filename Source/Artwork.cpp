#include "Artwork.h"
#include "generated/Generated.h"

using Element = jam::Document::Element;

jam::String getCoordinateText (float coordinate)
{
    static constexpr int decimalPlaces { 3 };

    return jam::String { static_cast<double> (coordinate), decimalPlaces };
}

static const auto& getShiftedAttributes()
{
    static const auto shiftedAttributes (
        []
        {
            using CoordinatePairs = jam::Array<std::pair<jam::Identifier, jam::Identifier>>;
            jam::HashMap<jam::Identifier, CoordinatePairs> coordinateKeys;

            coordinateKeys.try_emplace (Id::rect, CoordinatePairs { std::pair { Id::x, Id::y } });
            coordinateKeys.try_emplace (Id::ellipse, CoordinatePairs { std::pair { Id::cx, Id::cy } });
            coordinateKeys.try_emplace (Id::circle, CoordinatePairs { std::pair { Id::cx, Id::cy } });
            coordinateKeys.try_emplace (Id::line, CoordinatePairs { std::pair { Id::x1, Id::y1 }, std::pair { Id::x2, Id::y2 } });

            jam::Function::Map<jam::Identifier, sizeof (CoordinatePairs), jam::HashMap<jam::Identifier, jam::String> (const Element&, float, float)> shiftedAttributes;

            shiftedAttributes.add (Id::path,
                [] (const jam::Identifier&, const Element& element, float moveX, float moveY)
                {
                    auto path { jam::Svg::getElementPath (element).transformedBy (jam::AffineTransform::translation (moveX, moveY)) };

                    jam::HashMap<jam::Identifier, jam::String> shifted;
                    shifted.insert ({ Id::d, jam::Svg::Format::pathToString (path) });
                    return shifted;
                });

            for (auto& [tag, keyPairs] : coordinateKeys)
                shiftedAttributes.add (tag,
                    [coordinatePairs = std::move (keyPairs)] (const jam::Identifier&, const Element& element, float moveX, float moveY)
                    {
                        jam::HashMap<jam::Identifier, jam::String> shifted;

                        for (const auto& [xKey, yKey] : coordinatePairs)
                        {
                            shifted.insert ({ xKey, getCoordinateText (element.get<jam::String> (xKey, {}).getFloatValue() + moveX) });
                            shifted.insert ({ yKey, getCoordinateText (element.get<jam::String> (yKey, {}).getFloatValue() + moveY) });
                        }

                        return shifted;
                    });

            return shiftedAttributes;
        }());

    return shiftedAttributes;
}

jam::String getArtworkSvg (const Element& artwork, float deltaX, float deltaY, std::string_view groupId)
{
    static constexpr int artworkDepth { 2 };

    if (deltaX == 0.0f and deltaY == 0.0f)
        return jam::Xml::getText (artwork, artworkDepth);

    const auto& shiftedAttributes { getShiftedAttributes() };

    if (shiftedAttributes.contains (artwork.id))
        return jam::Xml::getText (artwork,
            shiftedAttributes.get (artwork.id, artwork, deltaX, deltaY),
            artworkDepth);

    jam::ConsoleApplication::fail (text::Diagnostics::failArtworkShift + Id::diagnosticSeparator.toString() + groupId
                                   + Id::diagnosticSeparator + artwork.id);
}
