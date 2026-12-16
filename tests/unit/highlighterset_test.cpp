/*
 * Copyright (C) 2026
 *
 * This file is part of klogg.
 *
 * klogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#include <catch2/catch.hpp>

#include <QSettings>
#include <QTemporaryDir>

#include "highlighterset.h"

namespace {

HighlighterSet loadSet( const QList<QPair<QString, bool>>& patterns )
{
    QTemporaryDir dir;
    REQUIRE( dir.isValid() );

    QSettings settings( dir.filePath( "highlighters.ini" ), QSettings::IniFormat );
    settings.beginGroup( "HighlighterSet" );
    settings.setValue( "version", 3 );
    settings.setValue( "name", "test set" );
    settings.setValue( "id", "test-set" );
    settings.beginWriteArray( "highlighters" );
    for ( int i = 0; i < patterns.size(); ++i ) {
        settings.setArrayIndex( i );
        settings.setValue( "regexp", patterns[ i ].first );
        settings.setValue( "ignore_case", patterns[ i ].second );
        settings.setValue( "match_only", true );
        settings.setValue( "use_regex", true );
        settings.setValue( "fore_colour", "#ff0000" );
        settings.setValue( "back_colour", "#00ff00" );
    }
    settings.endArray();
    settings.endGroup();
    settings.sync();

    HighlighterSet set;
    set.retrieveFromStorage( settings );
    return set;
}

} // namespace

SCENARIO( "Highlighter set reuses its compiled matcher across lines", "[highlighterset]" )
{
    const auto set = loadSet( { { "error", true }, { "warn[0-9]+", false } } );

    WHEN( "matching different lines repeatedly" )
    {
        HighlightedMatchRanges matches;

        REQUIRE( set.matchLine( "ERROR: disk full", matches )
                 == HighlighterMatchType::WordMatch );
        REQUIRE( matches.matches().size() == 1u );
        REQUIRE( matches.matches().front().startColumn() == 0_lcol );
        REQUIRE( matches.matches().front().size() == 5_length );

        REQUIRE( set.matchLine( "nothing interesting", matches )
                 == HighlighterMatchType::NoMatch );
        REQUIRE( matches.empty() );

        REQUIRE( set.matchLine( "a warn42 happened", matches )
                 == HighlighterMatchType::WordMatch );
        REQUIRE( matches.matches().size() == 1u );
        REQUIRE( matches.matches().front().startColumn() == 2_lcol );
        REQUIRE( matches.matches().front().size() == 6_length );
    }

    WHEN( "multiple highlighters match the same line" )
    {
        HighlightedMatchRanges matches;
        REQUIRE( set.matchLine( "error: warn1", matches )
                 == HighlighterMatchType::WordMatch );
        REQUIRE( matches.matches().size() == 2u );
    }
}
