#!/usr/bin/env perl
# Regenerates the researched fits (src/core/fit_data.cpp) from the ladders, design/ladders/<id>.md
# (each fit's name, year, real or field mod, and note), and design/fit_figures.md (its numbers),
# #267: the text between the "BEGIN GENERATED" and "END GENERATED" lines is replaced. A ladder step
# the game can't fit yet is listed in the figures' LEFT OUT section and skipped. Each ladder's
# "Armour by zone" section (#315, design/armour.md) gives the armour fits by zone, with their
# weights, and the plane's normal gross weight. Run from the repo root, then clang-format the file:
#   perl tools/fit-data/gen.pl && clang-format -i src/core/fit_data.cpp
use strict;
use warnings;

my $figures = 'design/fit_figures.md';
my $cpp = 'src/core/fit_data.cpp';
# The built fighters' ladder files, in the roster's order, and their PlaneIds.
my @planes = (
    ['p26a', 'P26A'], ['he51b', 'He51B'], ['p12e', 'P12E'], ['ar65', 'Ar65E'], ['p36a', 'P36A'],
    ['bf109b', 'Bf109B'], ['fury1', 'Fury1'], ['gauntlet2', 'Gauntlet2'], ['gladiator1', 'Gladiator1'],
    ['hurricane1', 'Hurricane1'], ['spitfire1', 'Spitfire1'], ['bf109e3', 'Bf109E3'],
    ['bf109f4', 'Bf109F4'], ['fw190a3', 'Fw190A3'], ['bf110c', 'Bf110C'], ['ju87d', 'Ju87D'],
    ['p40b', 'P40B'], ['p40e', 'P40E'], ['f4f4', 'F4F4'], ['p38f', 'P38F'],
    ['beaufighter1', 'Beaufighter1'], ['hurricane2c', 'Hurricane2c'], ['spitfire5b', 'Spitfire5b'],
    # The fighters of 1943-45 (#247).
    ['bf109g6', 'Bf109G6'], ['fw190a8', 'Fw190A8'], ['fw190f8', 'Fw190F8'], ['fw190d9', 'Fw190D9'],
    ['typhoon1b', 'Typhoon1b'], ['spitfire9', 'Spitfire9'], ['mosquito6', 'Mosquito6'],
    ['tempest5', 'Tempest5'], ['p47d', 'P47D'], ['f6f3', 'F6F3'], ['p51b', 'P51B'], ['f4u1d', 'F4U1D'],
    ['p51d', 'P51D'],
    # Japan's (design/japan.md).
    ['a2n', 'A2N3'], ['ki10', 'Ki10'], ['a5m4', 'A5M4'], ['ki27b', 'Ki27b'],
    ['a6m2', 'A6M2'], ['ki43', 'Ki43'], ['ki45', 'Ki45'], ['ki44', 'Ki44'],
    ['ki61', 'Ki61'], ['a6m5', 'A6M5'], ['ki84', 'Ki84'], ['n1k2', 'N1K2']);
my %enum = map { $_->[0] => $_->[1] } @planes;
# The researched parts, as the fitting screen numbers them (core/fit_data.hpp).
my %part = ('ENGINE' => 0, 'GUNS' => 1, 'FUEL' => 2, 'BOMBS' => 4, 'WING FLAPS' => 5);
# The armour zones (#315), in their order: each its own part after the rear gunner (FitPart).
my @zones = qw(PILOT ENGINE WINGS TAIL FUSELAGE TANKS);
my %zone = map { $zones[$_] => $_ } 0 .. $#zones;
my $first_zone_part = 10;
my %calibre = map { $_ => 1 } qw(Rifle Heavy Cannon20 Cannon40 Cannon23 Cannon30 Cannon30L Cannon37 Cannon57);
# A gun's id (design/sound_guns.md, The gun types) and its GunType.
my %gun_type = (
    'browning-303' => 'Browning303', 'vickers-303' => 'Vickers303', 'lewis-303' => 'Lewis303',
    'vickers-k'    => 'VickersK',    'browning-30' => 'Browning30', 'browning-50' => 'Browning50',
    'mg17'         => 'Mg17',        'mg15'        => 'Mg15',       'mg81'        => 'Mg81',
    'mg131'        => 'Mg131',       'mg-ff'       => 'MgFf',       'mg151-20'    => 'Mg151_20',
    'hispano-ii'   => 'HispanoII',   'hispano-v'   => 'HispanoV',   'an-m2-20'    => 'AnM2_20',
    'madsen-23'    => 'Madsen23',    'mk108'       => 'Mk108',      'mk101'       => 'Mk101',
    'bk37'         => 'Bk37',        'vickers-s'   => 'VickersS',   'molins-57'   => 'Molins57',
    'm61a2'        => 'M61a2',
    # Japan's (design/sound_guns.md, Japan's guns).
    'type89'       => 'Type89',      'ho103'       => 'Ho103',      'type3-13'    => 'Type3_13',
    'type99-2'     => 'Type99_2',    'ho5'         => 'Ho5',        'ho3'         => 'Ho3',
);

sub cq {
    my $s = shift;
    $s =~ s/`//g;
    my $bs = chr(92);
    die "a backslash in: $s\n" if index($s, $bs) >= 0;
    $s =~ s/"/$bs"/g;
    return chr(34) . $s . chr(34);
}

sub fl {
    my $v = shift;
    return '0.0f' if !defined $v || $v eq '';
    $v =~ s/,//g;
    die "not a number: $v\n" unless $v =~ /^-?\d+(\.\d+)?$/;
    return ($v =~ /\./ ? $v : "$v.0") . 'f';
}

# The figures, by "id part step"; and the ladder steps left out (its LEFT OUT section), by
# "id PART step".
my (%fig, %left);
open my $fh, '<:encoding(UTF-8)', $figures or die "$figures: $!\n";
my $sec = '';
while (my $l = <$fh>) {
    chomp $l;
    if ($l =~ /^## (\w+)/) { $sec = $1; next; }
    next unless $l =~ /^\| (?!Plane|---)/;
    my @c = map { s/^\s+|\s+$//gr } split /\|/, $l;
    shift @c;
    if ($sec eq 'LEFT') {
        my ($id, $pname, $step) = @c;
        die "$figures: unknown plane $id\n" unless $enum{$id};
        die "$figures: unknown part $pname\n" unless exists $part{$pname};
        $left{"$id $pname $step"} = 1;
        next;
    }
    next unless exists $part{$sec};
    my ($id, $step) = (shift @c, shift @c);
    die "$figures: unknown plane $id\n" unless $enum{$id};
    my $key = "$id $part{$sec} $step";
    die "$figures: $key twice\n" if $fig{$key};
    $fig{$key} = { sec => $sec, cols => [@c] };
}
close $fh;

# A ladder's "Armour by zone" section: its table rows and the plane's normal gross weight, read up
# to the next heading after the table. Dies on anything the game can't take.
sub armour_section {
    my ($in, $md, $en, $armour, $gross) = @_;
    my ($lb, $in_table, @rows);
    while (my $l = <$in>) {
        chomp $l;
        last if $in_table && $l =~ /^#/;
        if ($l =~ /^\*\*Normal gross weight: ([\d,]+) lb\*\*/) {
            die "$md: two gross weights\n" if defined $lb;
            ($lb = $1) =~ s/,//g;
            next;
        }
        next unless $l =~ /^\| /;
        $in_table = 1;
        next if $l =~ /^\| (Zone|---)/;
        my @c = map { s/^\s+|\s+$//gr } split /\|/, $l;
        shift @c;
        die "$md: an armour row without 9 columns: $l\n" unless @c == 9;
        push @rows, [@c];
    }
    die "$md: no normal gross weight in the armour section\n" unless defined $lb;
    die "$md: no armour table\n" unless @rows;
    push @$gross, "    {PlaneId::$en, " . fl($lb) . "},";

    my (%steps, %none, %kit);
    for my $r (@rows) {
        my ($zname, $step, $name, $year, $rf, $covers, $weight, $note) = @$r;
        die "$md: unknown zone $zname\n" unless exists $zone{$zname};
        my $z = $zone{$zname};
        die "$md: $zname $step twice\n" if $steps{$z}{$step}++;
        my $factory = ($name =~ s/ \(FACTORY\)$//) ? 'true' : 'false';
        die "$md: name over 21 characters: $name\n" if length($name) > 21;
        $year = 0 if $year eq '' || $year eq "\x{2014}";
        die "$md: year $year\n" unless $year =~ /^\d+$/;
        my $real = ($rf eq 'F') ? 'false' : 'true';
        my $bits = 0;
        if ($covers ne "\x{2014}") {
            (my $list = $covers) =~ s/\s*\(.*$//;
            for my $c (split /,\s*/, $list) {
                die "$md: $zname $step covers $c\n" unless exists $zone{$c};
                $bits |= 1 << $zone{$c};
            }
        }
        die "$md: $zname $step: weight $weight\n" unless $weight =~ /^(-?\d+)/;
        my $charged = $1;
        if ($name eq 'NONE') {
            die "$md: $zname NONE twice\n" if $none{$z}++;
            die "$md: $zname NONE covers zones\n" if $bits;
        } else {
            die "$md: $zname $step doesn't cover its own zone\n" unless $bits & (1 << $z);
            my $k = $kit{$name} //= { covers => $bits, weight => $charged, year => $year,
                note => $note, real => $real, factory => $factory, in => 0 };
            die "$md: $name differs between its zones\n"
                if $k->{covers} != $bits || $k->{weight} != $charged || $k->{year} != $year
                || $k->{note} ne $note || $k->{real} ne $real || $k->{factory} ne $factory;
            die "$md: $name twice in $zname\n" if $k->{in} & (1 << $z);
            $k->{in} |= 1 << $z;
        }
        die "$md: a backslash or quote in a note\n" if $note =~ /["\\]/;
        die "$md: a non-ASCII character in $zname $step\n" if "$name$note" =~ /[^\x20-\x7e]/;
        push @$armour, "    {PlaneId::$en, " . ($first_zone_part + $z) . ", $step, " . cq($name)
            . ", $year, $real, $factory, $bits, " . fl($charged) . ",\n     " . cq($note) . "},";
    }
    for my $z (0 .. $#zones) {
        die "$md: $zones[$z] has no NONE\n" unless $none{$z};
        my $n = scalar keys %{ $steps{$z} };
        for my $s (0 .. $n - 1) {
            die "$md: $zones[$z] skips step $s\n" unless $steps{$z}{$s};
        }
    }
    for my $name (sort keys %kit) {
        die "$md: $name isn't listed in every zone it covers\n" if $kit{$name}{in} != $kit{$name}{covers};
    }
}

my (@fits, @guns, @armour, @gross);
for my $p (@planes) {
    my ($id, $en) = @$p;
    my $md = "design/ladders/$id.md";
    open my $in, '<:encoding(UTF-8)', $md or die "$md: $!\n";
    my (%seen, %skipped);
    my $had_armour = 0;
    while (my $l = <$in>) {
        chomp $l;
        # Armour has its own table by zone (#315, design/armour.md), whose ENGINE rows aren't the
        # engine's: read it on its own. The other parts' ladder table comes before it.
        if ($l =~ /^## Armour by zone/) {
            armour_section($in, $md, $en, \@armour, \@gross);
            $had_armour = 1;
            last;
        }
        next unless $l =~ /^\| ([A-Z ]+?) \| (\d+) \|/;
        my $pname = $1;
        next unless exists $part{$pname};
        # A step left out must be its part's last, or the steps after it would be misnumbered.
        die "$md: $pname $2 comes after left-out step $skipped{\"$id $pname\"}\n"
            if defined $skipped{"$id $pname"};
        if (delete $left{"$id $pname $2"}) {
            $skipped{"$id $pname"} = $2;
            next;
        }
        my @c = map { s/^\s+|\s+$//gr } split /\|/, $l;
        shift @c;
        my (undef, $step, $name, $year, $rf, undef, undef, $note) = @c;
        my $pt = $part{$pname};
        my $key = "$id $pt $step";
        die "$md: $key twice\n" if $seen{$key}++;
        $year = 0 if $year eq '';
        my $real = ($rf eq 'F') ? 'false' : 'true';
        my ($hp, $mph, $fpm, $ceil, $hours, $speed, $climb) = ('', '', '', '', '', 1, 1);
        my ($bombs, $lb) = (-1, '');
        my ($first, $count) = (0, 0);
        my $f = delete $fig{$key};
        if ($f) {
            my @v = @{ $f->{cols} };
            if ($pt == 0) {
                ($hp, $mph, $fpm, $ceil) = @v;
            } elsif ($pt == 2) {
                $hours = $v[0];
            } elsif ($pt == 4) {
                if ($v[0] eq 'none') { $bombs = 0; $lb = 0; }
                elsif ($v[0] =~ /^(\d+) x ([\d.,]+)$/) { $bombs = $1; $lb = $2; }
                else { die "$figures: $key: bombs $v[0]\n"; }
            } elsif ($pt == 1) {
                $first = scalar @guns;
                for my $e (split /\s*;\s*/, $v[0]) {
                    my @w = split /\s+/, $e;
                    my ($cal, $rpm, $rounds, $side, $gun) = splice @w, 0, 5;
                    die "$figures: $key: calibre $cal\n" unless $calibre{$cal};
                    die "$figures: $key: gun " . ($gun // '(none)') . "\n"
                        unless defined $gun && $gun_type{$gun};
                    my ($barrels, $tracer, $sync) = (1, 'false', 'false');
                    for (@w) {
                        if (/^x(\d+)$/) { $barrels = $1; }
                        elsif ($_ eq 'tracer') { $tracer = 'true'; }
                        elsif ($_ eq 'sync') { $sync = 'true'; }
                        else { die "$figures: $key: $_\n"; }
                    }
                    my @sides = ($side =~ /^\x{b1}(.*)$/) ? ("-$1", $1) : ($side);
                    for my $s (@sides) {
                        $s = "0" if $s eq '-0';
                        push @guns, "    {Calibre::$cal, " . fl($rpm) . ", $rounds, " . fl($s)
                            . ", $barrels, $tracer, GunType::$gun_type{$gun}, $sync},";
                    }
                }
                $count = scalar(@guns) - $first;
            }
            # A measured cost, on a fuel or gun fit: its last column.
            if ($pt == 1 || $pt == 2) {
                my $cost = $v[1] // '';
                $speed = $1 if $cost =~ /speed ([\d.]+)/;
                $climb = $1 if $cost =~ /climb ([\d.]+)/;
            }
        } elsif ($step > 0 && $pt != 5) {
            die "$md: $key has no figures in $figures\n";
        }
        push @fits, "    {PlaneId::$en, $pt, $step, " . cq($name) . ", $year, $real,\n     "
            . cq($note) . ",\n     " . join(', ', fl($hp), fl($mph), fl($fpm), fl($ceil), fl($hours),
            fl($speed), fl($climb)) . ", $bombs, " . fl($lb) . ", $first, $count},";
    }
    close $in;
    die "$md: no Armour by zone section\n" unless $had_armour;
}
die "figures without a ladder row: " . join(', ', sort keys %fig) . "\n" if %fig;
die "left out without a ladder row: " . join(', ', sort keys %left) . "\n" if %left;

my $table = "// BEGIN GENERATED by tools/fit-data/gen.pl from design/ladders and design/fit_figures.md.\n"
    . "constexpr std::array<FitGun, " . scalar(@guns) . "> kGuns{{\n" . join("\n", @guns) . "\n}};\n\n"
    . "constexpr std::array<LadderStep, " . scalar(@fits) . "> kFits{{\n" . join("\n", @fits) . "\n}};\n\n"
    . "constexpr std::array<ArmourStep, " . scalar(@armour) . "> kArmour{{\n" . join("\n", @armour) . "\n}};\n\n"
    . "constexpr std::array<PlaneGross, " . scalar(@gross) . "> kGross{{\n" . join("\n", @gross) . "\n}};\n"
    . "// END GENERATED\n";

open my $src, '<:encoding(UTF-8)', $cpp or die "$cpp: $!\n";
local $/;
my $text = <$src>;
close $src;
$text =~ s{// BEGIN GENERATED.*?// END GENERATED\n}{$table}s or die "no generated block in $cpp\n";
open my $out, '>:encoding(UTF-8)', $cpp or die "$cpp: $!\n";
print $out $text;
close $out;
print scalar(@fits), " fits, ", scalar(@guns), " gun entries, ", scalar(@armour), " armour rows, ",
    scalar(@gross), " gross weights\n";
