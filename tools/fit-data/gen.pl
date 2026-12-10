#!/usr/bin/env perl
# Regenerates the researched fits (src/core/fit_data.cpp) from the ladders, design/ladders/<id>.md
# (each fit's name, year, real or field mod, and note), and design/fit_figures.md (its numbers),
# #267: the text between the "BEGIN GENERATED" and "END GENERATED" lines is replaced. A ladder step
# the game can't fit yet is listed in the figures' LEFT OUT section and skipped. Run from the
# repo root, then clang-format the file:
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
    ['p51d', 'P51D']);
my %enum = map { $_->[0] => $_->[1] } @planes;
# The researched parts, as the fitting screen numbers them (core/fit_data.hpp).
my %part = ('ENGINE' => 0, 'GUNS' => 1, 'FUEL' => 2, 'BOMBS' => 4, 'WING FLAPS' => 5);
my %calibre = map { $_ => 1 } qw(Rifle Heavy Cannon20 Cannon40 Cannon23 Cannon30 Cannon30L Cannon37 Cannon57);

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

my (@fits, @guns);
for my $p (@planes) {
    my ($id, $en) = @$p;
    my $md = "design/ladders/$id.md";
    open my $in, '<:encoding(UTF-8)', $md or die "$md: $!\n";
    my (%seen, %skipped);
    while (my $l = <$in>) {
        chomp $l;
        # Armour has its own table by zone (#315, design/armour.md), whose ENGINE rows aren't the engine's.
        last if $l =~ /^## Armour by zone/;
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
                    my ($cal, $rpm, $rounds, $side) = splice @w, 0, 4;
                    die "$figures: $key: calibre $cal\n" unless $calibre{$cal};
                    my ($barrels, $tracer) = (1, 'false');
                    for (@w) {
                        if (/^x(\d+)$/) { $barrels = $1; }
                        elsif ($_ eq 'tracer') { $tracer = 'true'; }
                        else { die "$figures: $key: $_\n"; }
                    }
                    my @sides = ($side =~ /^\x{b1}(.*)$/) ? ("-$1", $1) : ($side);
                    for my $s (@sides) {
                        $s = "0" if $s eq '-0';
                        push @guns, "    {Calibre::$cal, " . fl($rpm) . ", $rounds, " . fl($s)
                            . ", $barrels, $tracer},";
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
}
die "figures without a ladder row: " . join(', ', sort keys %fig) . "\n" if %fig;
die "left out without a ladder row: " . join(', ', sort keys %left) . "\n" if %left;

my $table = "// BEGIN GENERATED by tools/fit-data/gen.pl from design/ladders and design/fit_figures.md.\n"
    . "constexpr std::array<FitGun, " . scalar(@guns) . "> kGuns{{\n" . join("\n", @guns) . "\n}};\n\n"
    . "constexpr std::array<LadderStep, " . scalar(@fits) . "> kFits{{\n" . join("\n", @fits) . "\n}};\n"
    . "// END GENERATED\n";

open my $src, '<:encoding(UTF-8)', $cpp or die "$cpp: $!\n";
local $/;
my $text = <$src>;
close $src;
$text =~ s{// BEGIN GENERATED.*?// END GENERATED\n}{$table}s or die "no generated block in $cpp\n";
open my $out, '>:encoding(UTF-8)', $cpp or die "$cpp: $!\n";
print $out $text;
close $out;
print scalar(@fits), " fits, ", scalar(@guns), " gun entries\n";
